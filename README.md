# SpiceDoorstop

Custom version of UnityDoorstop for spice2x Unity games.
Based on code from NeighTools/UnityDoorstop and TeamTofuShop/segatools.

## How to install:

1. Download zip archive from the latest release.
2. Extract the archive to the root game folder (next to spice64.exe).
3. (Assuming you want to use BepInEx) Download stable build of BepInEx, extract **only the BepInEx folder** from the archive into the same folder.
4. Add doorstop.dll to "Inject DLL Hooks" in spicecfg (or use "-k doorstop.dll" command line argument).
5. Adjust doorstop_config.ini if needed.
