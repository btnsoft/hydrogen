# Automated runs

`HYDROGEN_AUTOPILOT` scripts input and screenshots by frame number. Time advances 16 ms per frame, so runs are repeatable:

```sh
HYDROGEN_AUTOPILOT="20 click 480 320; 70 shot /tmp/hello.tga; 71 quit" ./HelloWorld
```

Commands: `click x y`, `move x y`, `key NAME`, `text STR`, `shot PATH`, `quit` (see `engine/src/hydrogen/core/Autopilot.h`).

The autopilot also seeds `Random::global()` with 1 (or with `HYDROGEN_SEED`). `Random` (PCG32) gives the same numbers on every platform, so a scripted run draws the same screens on macOS, Windows and Android; use it instead of `rand()`, and draw each number in its own statement, because the order in which function arguments are evaluated differs between compilers.

Android apps have no environment, so there the script is read once from `autopilot.txt` in the app's files folder, and relative screenshot paths are written next to it:

```sh
F=/sdcard/Android/data/org.hydrogen.match3/files
echo "90 shot match3.tga; 91 quit" | adb shell "cat > $F/autopilot.txt; chmod 666 $F/autopilot.txt"
adb shell am start -n org.hydrogen.match3/org.libsdl.app.SDLActivity
adb pull $F/match3.tga
```

