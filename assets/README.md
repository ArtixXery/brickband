# Game files

Put the files of your own copy of **LEGO Rock Band (Xbox 360)** here, so that this file exists:

```
assets/default.xex
```

The whole disc content goes in this folder. Extract it from your disc or ISO with
[extract-xiso](https://github.com/XboxDev/extract-xiso/releases).

The build needs `default.xex` (the code is recompiled from it); the game needs everything else.
The expected executable has CRC32 `690A0CF1` (8,761,344 bytes, title ID `575207F0`, XDK 2.0.8276);
`LRBRecomp.exe` warns at startup if yours is different. `python scripts/xex_info.py assets/default.xex` identifies it.

Nothing in this folder is tracked by git.
