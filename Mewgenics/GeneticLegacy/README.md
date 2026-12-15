# Genetic Legacy

See all six of Tink’s breeding insights from day one. The first kitten still
earns the Fancy Bow. Claim rewards at 11, 21, …, 81 donated kittens to raise
the inherited stat ceiling from 7 to 15, one point at a time. Further batches
of ten earn 25 coins each.

Stimulation still determines which parent supplies each stat. The parents’
average permanent modifier then gives the kitten a chance to gain or lose
one point, with injuries counting half and a minimum stat of 3. Each positive
point gives 12.5% below 7, then 10% at 7 down to 3% at 14. Each negative point
gives 5%. Equipment and temporary buffs don’t count.

After Appeal, regular strays get at least one stat of 7 at ceiling 8, two at
9. The guaranteed value rises by one every two tiers, ending at two 10s or
better. Special strays stay unchanged.

## House roster

Click **Roster** or press H at home. **Potential** ranks residents by expected
kitten stat total with a hypothetical identical mate. Compare it with **Base**
to see the expected change. Signed percentages show the chance to gain or
lose one point under Tink’s current ceiling. A real mate changes these odds.
Gold marks the highest score before rounding. K means kitten, including
permanent kittens. R means retired.

Page with Next/Prev, the wheel or arrow keys. Close with H, Escape, right
click or Close. On Deck use mouse controls or map H. Names use Latin-1.

## Install and remove

Use Steam build 25143593, vanilla or BodyWear only. Back up the executable
and saves first. Build here on x86-64 Linux with Python 3, Pillow 9.1+,
fontconfig, DejaVu Sans Bold, GCC, GNU binutils and SDL3 and OpenGL headers:

```sh
python3 build.py "/path/to/Mewgenics/Mewgenics.exe" "Genetic Legacy.exe"
```

With the game closed, install the output as `Mewgenics.exe`. Copy `data/`
into `GeneticLegacy/` beside the executable. Add `-modpaths GeneticLegacy`
to Steam launch options. Labels and rewards are English only.

Append `--with-collars` to include [Recommended Class](Collars.md).

Use a new campaign. Removing the mod won’t undo inherited stats or reward
history. Restore the original executable and pre-mod saves, remove the launch
option and delete `GeneticLegacy/`. Steam updates may replace the executable.
Full donation progression and stray generation remain unverified in campaign.
