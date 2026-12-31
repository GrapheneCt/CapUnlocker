# CapUnlocker

Unlocks some non-game capabilities for PS Vita homebrew apps.
Plugin has been tested only on 3.65.

Currently available:

- Allow mounting some virtual drives like cache0:
- Allow using 4th core for game applications
- Allow using virtual machine threadmgr functions (ForVM and ForMono)
- Allow using all of the thread attributes
- Allow using `int sceAppMgrGrowMemory(SceSize size, int killMiniApps)` to grow the MAIN memory budget of game applications up to 381 MiB
- Remove GPU kernel driver per-process render target and sync object limit

Install under *KERNEL
