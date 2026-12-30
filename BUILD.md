# Build

The complete source of `WorkoutPlus.asi` is `src/WorkoutPlus.cpp`. It only needs the header files of the VISE SDK (`sdk/include` from the VISE 1.0.1 source).

Built with zig 0.17.1:

```
zig c++ -target x86_64-windows-gnu -std=c++20 -O2 -s -shared -I<VISE>/sdk/include src/WorkoutPlus.cpp -o WorkoutPlus.dll
```

Then rename `WorkoutPlus.dll` to `WorkoutPlus.asi`.

SHA-256 of the released `WorkoutPlus.asi` (0.1.0):

```
8f988b1961a74fa1aa86316e2c487aa8eaf0afb09863929199facdd0e20e6edf
```

## What it does

- Reads `WorkoutPlus.ini` next to the plugin.
- Looks for the game script with the gym in it, in the memory of the game. It is only changed if every place to be changed looks exactly like in version 1.0.2.1.
- For level 3 of the treadmill and the bike: new times for the first four parts of the program, the other seven parts are skipped, and one rate for how fast you get tired.
- The original values are put back when the plugin is unloaded.
- Writes a few lines to the VISE log.

## What it does not do

- No internet access.
- No files are created or changed by the plugin itself, apart from the log lines through VISE.
- No other programs are started. It only reads and writes the memory of the game it runs in.
