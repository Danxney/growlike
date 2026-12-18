# GrowLike

Growtopia-inspired C++ sandbox game for Android. Built with pure C++ rendering on Android, no external assets required.

## Screens

- **Main Menu** — Play / Settings / Credits
- **Login** — Guest / User toggle, username & password fields, BACK (bottom-left), LOGIN (bottom-right)
- **World Menu** — "Create World:" input box (max 16 chars), horizontal world list, BACK (bottom-left), ENTER (bottom-right)
- **Slide transitions** between screens

## Build

Requires Android NDK toolchain (clang++, aapt2, d8, apksigner). Run inside AndroidHarness:

```sh
cd cpp/growlike
sh build.sh
```

Output: `build/com.example.growlike.apk`

## Network

The project includes a `Network` stub class (in `cpp/game.h`) with `connect()`, `login()`, `fetchWorlds()`, `createWorld()`, and `joinWorld()`. Wire these to real sockets/WebSocket for internet play.

## License

[MIT](LICENSE)
