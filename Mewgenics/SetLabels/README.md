# Set Labels

Set Labels adds a line to English item tooltips listing the sets an item
belongs to. It keeps the original effects and icons. Items without a set and
the Rune of Perthro, which already explains its wildcard effect, keep their
original descriptions. There are no controls, executable patches or save changes.

Tested on Steam build 25143593 under Proton with BodyWear and Genetic Legacy.
Use Python 3.9+ from this directory with your own game archive:

```sh
game="/path/to/steamapps/common/Mewgenics"
python3 test_labels.py "$game/resources.gpak"
python3 build.py "$game/resources.gpak"
```

With the game closed, copy the generated `SetLabels` folder beside
`Mewgenics.exe`. Set Steam launch options to `-modpaths SetLabels`, or
`-modpaths GeneticLegacy SetLabels` when using both. To uninstall, remove
`SetLabels` from the options and delete its folder. Remove `-modpaths` if
there are no remaining mods.

The builder reads the base game, so it won't reflect set changes from other
mods. Mods replacing the same descriptions may conflict. After game updates,
remove the previous generated folder and rebuild. Keep the generated files
private because they contain game text.
