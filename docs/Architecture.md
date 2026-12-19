# How MapJump works

MapJump starts the installed Unity player in the same process as the launcher. It uses the game's IL2CPP runtime and map data. It does not patch the original executable or redistribute the game.

## Startup

1. [portable.hpp](../src/portable.hpp) checks the directory next to MapJump.exe. Unity expects a data directory named after the executable. A local directory junction lets the two launchers share the original data. Existing paths are only accepted if they resolve to the same directory.
2. [launcher.cpp](../src/launcher.cpp) checks the Unity build ID, starts a Windows timer, and calls UnityMain. Once the runtime is ready, [unity.hpp](../src/unity.hpp) resolves the IL2CPP functions used to look up objects, fields and methods.
3. [atlas.hpp](../src/atlas.hpp) reads the installed map and warp settings. Steam build 27499768 has 10 groups, 180 map pieces and 19 warp stations.

## From cursor to destination

[mapjump.hpp](../src/mapjump.hpp) reads the in-game cursor from the area map. For each visible room on the selected floor it transforms the cursor into local UI coordinates and divides by the room's displayed width and height. Candidates outside the room rectangle are discarded. A nearby point in the current room gets priority. F8 cycles the remaining candidates.

On an overhead map the two normalized coordinates determine world X and Z. A side-view map uses one coordinate for height and rotates the other along the room's horizontal axis. The missing dimension has to be determined from scene geometry.

For a different region the game first performs its native warp between stations. A pending request waits for the game to finish loading and unfreeze the player. Inactive rooms are enabled before collision queries.

[landing.hpp](../src/landing.hpp) casts downward rays, rejects steep surfaces and checks available headroom with a capsule. Overhead rooms can search up to 2.8 units around the cursor. Side-view rooms search along the depth axis. If a suitable floor is found, the launcher calls the player's Teleport method. F7 stores one return location in memory and does not reverse saves or story events.

## Compatibility and maintenance

The serialized field order, names of managed methods, and layout of Unity physics hits are specific to the tested build. After a game update, verify these assumptions and test local travel, overlapping rooms, cross-region travel and return on a backed-up save before changing the build ID.

For a release, update the version in [app.rc](../assets/app.rc), run the build and tests, then push the matching tag (for example, `v1.0.0`). The workflow checks that the version and tag match, verifies the ZIP, and publishes the ZIP and checksum. Pull requests and main branch pushes only build and test.
