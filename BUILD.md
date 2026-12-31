# Build

The complete source of `AmmoPlus.asi` is `src/AmmoPlus.cpp`. It only needs the header files of the VISE SDK (`sdk/include` from the VISE 1.0.1 source).

Built with zig 0.17.1:

```
zig c++ -target x86_64-windows-gnu -std=c++20 -O2 -s -shared -I<VISE>/sdk/include src/AmmoPlus.cpp -o AmmoPlus.dll
```

Then rename `AmmoPlus.dll` to `AmmoPlus.asi`.

SHA-256 of the released `AmmoPlus.asi` (0.1.1):

```
fe7b194f30ab7ef028f91385a8ffdd504c722227670e687ce388de7bb66d0758
```

## What it does

- Reads `AmmoPlus.ini` next to the plugin.
- Checks that the game is version 1.0.2.1, by its build stamp and by the code that reads the item table. Otherwise nothing is changed.
- Changes the limits for 27 kinds of ammo in the game's item table in memory. Each limit is only changed if it is the number the game is known to have there.
- Does this in a small thread right after the start, because the game cuts the ammo in a save down to the limits it has when it reads the save.
- The original values are put back when the plugin is unloaded.
- Writes a few lines to the VISE log.

## What it does not do

- No internet access.
- No files are created or changed by the plugin itself, apart from the log lines through VISE.
- No other programs are started. It only reads and writes the memory of the game it runs in.
