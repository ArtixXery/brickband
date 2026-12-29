# Downloadable content

**Status: the packages are read (2026-12-28); no song other than the disc's has been tried.**

The launcher's DLC page takes a folder of Xbox 360 packages (LIVE, PIRS, CON; the console's `<title ID>\00000002\` layout is
fine) and lists the ones turned on for the game, which reads them where they are. LRB's executable names `45410829`, the
title ID the first Rock Band's song packages are published under, as its alternate.

**Tried.** One package of `45410829`, "LRB Export Pack": listed, mounted and read on entering the menus, with no error. It
holds 45 songs, all of them on LRB's own disc (which has one more, `justfortonight`): it is LRB's songs for the *other* Rock
Band games, and adds nothing here. Leave it off.

**What the game may refuse.** Each song has a `rating` in its `songs.dta`; the disc's are 1, for all ages. LRB was sold as
listing only such songs. Where it checks that is not known yet.

`python scripts/dlc_info.py <folder>` lists a folder's packages, and `python scripts/stfs.py <package>` the files in one.
