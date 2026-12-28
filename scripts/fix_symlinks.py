"""Replace the symbolic links that git wrote as text files (Windows without Developer Mode) by copies of their targets.

Run from the repository's root after `git submodule update --init --recursive`: python scripts/fix_symlinks.py
"""
import os
import shutil
import subprocess

root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
git = lambda cwd, *a: subprocess.run(["git", *a], cwd=cwd, capture_output=True, check=True).stdout.decode("utf-8")
repos = [root] + git(root, "submodule", "foreach", "--quiet", "--recursive", "echo $toplevel/$sm_path").split("\n")
for repo in filter(None, (r.strip() for r in repos)):
    for entry in git(repo, "ls-files", "-s", "-z").split("\0"):
        if not entry.startswith("120000"):
            continue
        meta, name = entry.split("\t", 1)
        path = os.path.join(repo, name)
        link = git(repo, "cat-file", "blob", meta.split()[1])
        if os.path.islink(path) or not os.path.isfile(path):
            continue
        with open(path, "rb") as f:
            if f.read() != link.encode("utf-8"):
                continue  # replaced already
        target = os.path.normpath(os.path.join(os.path.dirname(path), link))
        if os.path.commonpath([root, target]) != root or not os.path.exists(target):
            print("skipped:", path, "->", link)
            continue
        os.remove(path)
        (shutil.copytree if os.path.isdir(target) else shutil.copyfile)(target, path)
        print("replaced:", os.path.relpath(path, root))
