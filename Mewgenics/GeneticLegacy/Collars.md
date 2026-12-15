# Recommended Class

**Recommended Class** marks the selected cat’s best available class in gold
and the next best in silver. The banner shows only the gold recommendation.
Each class weights three stats 4:2:1. For example, Hunter uses DEX, LCK and
SPD. The banner shows the first two. Scores include permanent changes and
injuries, exclude collar bonuses, and ignore abilities and party composition.
Ties prefer the cat’s current collar, then the first available match. Nothing
is equipped automatically.

## Build and install

Requires Steam build 25143593 and x86-64 Linux with Python 3, Pillow 9.1+,
fontconfig, DejaVu Sans Bold, GCC, GNU binutils and SDL3 and OpenGL headers.
Build from this folder using the original or a supported BodyWear executable:

```sh
python3 build.py "/path/to/Mewgenics/Mewgenics.exe" "Recommended Class.exe" --collars-only
```

For both mods follow [Genetic Legacy](README.md) instead. With the game
closed, back up the executable and saves, then install the output as
`Mewgenics.exe`. No data files or launch options are required for collars
alone. Restore the backup to remove the helper. Never restore an old
executable over a newer game build. Recommended Class writes no save data.
