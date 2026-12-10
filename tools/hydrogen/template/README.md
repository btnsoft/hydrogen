# @NAME@

A game made with [hydrogen](https://github.com/btnsoft/hydrogen).

```sh
cmake -S . -B build
cmake --build build
cd data && ../build/@NAME@
```

On Windows run `build\@NAME@.exe` from the `data` folder. For Android, from the engine's `platform/android` folder: `./gradlew installDebug -Pproject=<this folder>`.

The game is in `src/main.cpp`; its images, fonts and sounds are listed in `data/res.json`.
