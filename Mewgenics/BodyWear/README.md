# Body Wear

Returning from an adventure no longer wears out equipment or breaks worn gear.
When the game finishes processing a dead cat whose body was destroyed, it moves
each eligible equipped item to home storage as **Worn**. Already worn gear stays
worn. Being downed alone doesn't count. This doesn't restore spent charges,
broken gear, or items already removed by other effects. Quest items keep their
normal rules. The original Worn tooltip still describes the old return mechanic.

Requires the unmodified Windows executable from Steam build `25143593`, Python 3
and GNU binutils on x86-64 Linux. No mod loader or controls. From this directory:

```sh
game="$HOME/.steam/steam/steamapps/common/Mewgenics"
python3 build.py "$game/Mewgenics.exe" BodyWear.exe
```

The builder refuses other builds and existing outputs. **Back up your saves**
and wait for Steam Cloud to finish. With the game closed, keep a copy of the
original executable outside the game folder, then copy `BodyWear.exe` into the
game folder as `Mewgenics.exe`. Restore the original or verify files in Steam
to uninstall. Updates may remove the mod. Never restore an older executable
over a newer build. Removing the mod won't undo saved item changes.

`python3 test_wear.py "$game/Mewgenics.exe"` requires the original executable
and Python's `unicorn` package. It emulates equipment handling with synthetic
cats and inventory data. Full adventures and save persistence remain unverified.
