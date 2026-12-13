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

## Install and remove

Use Steam build 25143593, vanilla or BodyWear only. Back up the executable
and saves first. From this directory on x86-64 Linux with Python 3, GCC and
GNU binutils:

```sh
python3 build.py "/path/to/Mewgenics/Mewgenics.exe" "Genetic Legacy.exe"
```

With the game closed, install the output as `Mewgenics.exe`. Copy `data/`
into `GeneticLegacy/` beside the executable. Add `-modpaths GeneticLegacy`
to Steam launch options. No extra controls. Reward text is English only.

Use a new campaign. Removing the mod won’t undo inherited stats or reward
history. Restore the original executable and pre-mod saves, remove the launch
option and delete `GeneticLegacy/`. Steam updates may replace the executable.
Full donation progression and stray generation remain unverified in campaign.
