# Keep Retreat Rewards

After a defeat, choose **Return to World Map** to keep participating party members’ earned XP, levels, stat growth, and JP across jobs. The mod also keeps net increases in bag items when it can distinguish pickups from unequipped gear. It does not clear the mission, grant victory loot, or carry rewards into Retry.

This experimental mod targets **Enhanced, Steam build 24304444**, not Classic. It changes the restored party in memory, not save files. Save normally on the map to keep the result. Keep a separate manual save before testing. If a character cannot be matched safely, that character is skipped without blocking the rest of the party. Learned abilities, including those acquired from crystals, do not carry over. The current matching logic was tested against five captured retreats offline, but has not yet been confirmed in a live retreat.

**Build and install:** From this directory run `sh build.sh` with Zig 0.13.0, curl, and tar available. The script fetches MinHook 1.3.4. Place `build/KeepRetreatRewards.asi` in `scripts/` beside `FFT_enhanced.exe`. Install the x64 `dinput8.dll` from [Ultimate ASI Loader v10.0.5](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v10.0.5) beside the executable; do not overwrite another loader. On Steam Deck set the game’s Launch Options to `WINEDLLOVERRIDES="dinput8=n,b" %command%` before launching. Look for `Ready for Return to World Map` in `KeepRetreatRewards.log` beside the executable.

**Remove:** With the game closed, remove `scripts/KeepRetreatRewards.asi`. Remove the loader and launch option only if no other mods use them. Previously saved rewards stay in the save.
