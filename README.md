<img src="https://github.com/user-attachments/assets/20ea0dee-55dc-440e-a49c-d0d2eff3786d"/>

# Better 0.11 AKA MCPE 0.11.2
A mod making 0.11.1 a more consistent and stable version. All the features and fixes of the mod are optional and can be disabled in the config file located at /games/com.mojang/minecraftpe/better011.txt, where you can also set the port, title and the maximum amount of players for your local server multiplayer world

## Features
- Replaced dirt paths in villages with gravel
  - The ability to make dirt paths is removed as well
- Removed skin packs
- 0.11's boats are very slow, so their speed is increased 2.25 times to match newer boats
- Zombies no longer drop rotten flesh
  - Existing rotten flesh will be inedible
- Raw chicken won't give you the hunger effect anymore
- Removed the ability of baby squids to spawn
- Andesite, diorite and granite no longer generate
  - Their crafting recipes are removed too
- Added villages to flat worlds
- Survival won't be grayed out anymore when choosing to create a flat world
- Brought back item descriptions in furnaces
- Made coal, lapis and redstone ores smeltable, since diamond and emerald ones already were
- Baby zombies won't spawn anymore
- Implemented bold cyrillic letters
- Unrestrained creative mode: you can now use chests, furnaces, stonecutters, activate nether reactor cores, drop items, get the same block or item in multiple slots of your hotbar; added missing items to the creative menu
- Added missing and removed splashes

## Fixes
- Fixed players turning dark when being in a non-full block directly under a full one ([MCPE-8392](https://mojira.dev/MCPE-8392))
- Fixed a known bug of old MCPE where when you quit in a 2-block high area and rejoin, you get teleported all the way up ([MCPE-7037](https://mojira.dev/MCPE-7037))
- Fixed mushroom islands breaking the game when you get near them ([MCPE-8826](https://mojira.dev/MCPE-8826))
- All loaded chunks of non-flat worlds get saved now, preventing some terrain features getting cut off
- Fixed the stutter of minecarts and boats on chunk borders
- Fixed occurances of the player immediately getting up after using a bed ([MCPE-8785](https://mojira.dev/MCPE-8785))
- Fixed the constant stuttering and other issues of minecarts, boats and their riders in multiplayer
- Fixed the player's walk animation being slow when flying ([MCPE-5930](https://mojira.dev/MCPE-5930))
- Fixed autosaving not working on world loads subsequent to the first one ([MCPE-8658](https://mojira.dev/MCPE-8658))
- Fixed the fishing line being invisible or misplaced in multiplayer ([MCPE-9057](https://mojira.dev/MCPE-9057)) ([MCPE-9250](https://mojira.dev/MCPE-9250))
- Fixed the "Building terrain" text staying in the initial language after a language change ([MCPE-11966](https://mojira.dev/MCPE-11966))
- Fixed "Always day" worlds in multiplayer ([MCPE-8798](https://mojira.dev/MCPE-8798))
- Fixed villagers not spawning when the village is generated, the player rejoins the world and only then comes in proximity to the village; or under other circumstances ([MCPE-8443](https://mojira.dev/MCPE-8443))
- Fixed periodic freezing in the world selection screen when there's a server that is currently online ([MCPE-8833](https://mojira.dev/MCPE-8833))
- Fixed particles of previously eaten foods being shown when eating ([MCPE-8399](https://mojira.dev/MCPE-8399))
- Lava can now put on fire blocks that are 1 block away at most instead of 2 (this change was made by Mojang in 0.12.1), so that village blacksmiths won't burn anymore
- Changing gamemode of a world in the menu will no longer reset the time and inventory ([MCPE-8777](https://mojira.dev/MCPE-8777))
- Slimes now drop slimeballs ([MCPE-8510](https://mojira.dev/MCPE-8510))
- Fixed carpet duping ([MCPE-8853](https://mojira.dev/MCPE-8853))
- Fixed entities/mobs/players being invisible on servers if they were far away from the player and then got close ([MCPE-550](https://mojira.dev/MCPE-550))
- Fixed furnaces in blacksmiths not having their front side ([MCPE-8665](https://mojira.dev/MCPE-8665))
- Fixed not being able to scroll out of view of the just selected language ([MCPE-9150](https://mojira.dev/MCPE-9150))
- Fixed the player's hand in first-person view being rotated when another player is riding on a vehicle
- Fixed the villagers' texture always being the one of a farmer on servers ([MCPE-8422](https://mojira.dev/MCPE-8422))
- Fixed mobs having their walking animation speed freezed inside of vehicles

## Installation
If you want to play this mod on an Android device, you can install an MCPE APK with the mod bundled inside (recommended), or use Blocklauncher and install the mod as a Blocklauncher addon. You can also play this mod on Linux via Ninecraft. iOS and Windows are not supported yet.

### MCPE APKs with the mod bundled inside
1. There are three APKs: honeycomb (Android 3.0+, armeabi-v7a), gingerbread (Android 2.3.x, armeabi-v7a) and x86. Choose the one for your device and install it.
2. On Android 14+ devices you can only install the game with adb by using the `--bypass-low-target-sdk-block` flag.

### Blocklauncher
1. Have MCPE 0.11.1-2 installed. You can download it from the English Minecraft Wiki.
2. Have Blocklauncher Pro installed. Version 1.9.12 is the latest one for 0.11.1-2. The patched variant for new Android versions is available [here](http://www.nostalgiaforum.rf.gd/index.php?threads/156/) (Android 14+ devices still need adb).
3. [Download](https://github.com/N3xtery/Better-0.11/releases/latest/) the addon's APK and install it.

### Ninecraft
1. Have a working 0.11.1-2 Ninecraft installation.
2. Download the zip archive for your architecture (x86 or ARM).
3. Extract it to the same folder where the Ninecraft executable is.

## Building
Firstly, you need to build minIni, HookZz (for ARM only, the February 2018 version is among those which work best), subhook (for x86 only, requires patching for proper get_pc_thunk handling). Secondly, you need to have everything ready for android building, I personally use the following version of required tools: Android NDK r14b, Android build tools r22.0.1, Android tools r25.2.5, Android platform tools r19.0.2 and Android platform 9 (2.3.1) r02. For building a bundled APK you'll also need apktool, jarsigner, have the 0.11.1-2's APK extracted and the mod's assets injected. Finally, adjust the build script of your choosing, run it and hope for the best :)
