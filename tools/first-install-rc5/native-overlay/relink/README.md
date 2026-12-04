# BitNeryvo native updater: source and relink kit

This kit accompanies `picotool-reader.exe` and `picotool-protected-writer.exe` in the Windows updater. Both are based on Picotool 2.3.1 and statically link libusb 1.0.29 (LGPL-2.1-or-later). The writer adds the narrow WALLET UF2 and ROM-state guard in `source/protected-loader-main.patch` and `source/bitneryvo_wallet_guard.h`. The reader is unmodified Picotool. Neither binary contains a fixed device serial number. The updater passes a live, confirmed 16-digit ROM serial to the writer, which compares it with ROM GET_INFO before the WALLET operation.

The `source` directory has the complete Picotool, Pico SDK 2.3.1 and libusb 1.0.29 source archives used here. The SDK archive is from commit `079c6f39023649b154152db30f1d781e884879bc`. `objects/reader` and `objects/writer` hold all Picotool object archives and static libraries used at the final link step. `objects/libusb-1.0.a` is the original libusb archive. `licenses` contains the component notices, the LGPL text, GCC runtime license and exception, and mingw-w64 CRT notices.

On Ubuntu/WSL with `cmake`, `make`, `git`, `unzip`, and the `g++-mingw-w64-x86-64` toolchain installed:

```sh
bash build-from-source.sh
bash relink-objects.sh objects/libusb-1.0.a relinked
```

To use a modified libusb, build it for `x86_64-w64-mingw32` with `--disable-shared --enable-static`, then pass its `libusb-1.0.a` to `relink-objects.sh`. The script links both executables from the supplied machine-readable object archives. `build-from-source.sh /path/to/modified/libusb-source` instead rebuilds the complete source and refreshes the objects and binaries. The output is for local testing; the updater's SHA-256 pins intentionally reject changed binaries until reviewed and repackaged. Neither script accesses USB hardware.

The native binaries were checked for Windows PE imports and `version` output. Guard unit tests used two synthetic serials and rejected a different, absent, malformed, and all-zero serial. The original and a changed libusb archive were separately relinked from the supplied object archives. No hardware flash or live-device acceptance is claimed.

## Deutsch

Die beiden Windows-Programme binden libusb 1.0.29 statisch ein. Quellarchive, Maschinenobjekte, Linkskript und Lizenztexte liegen hier bei, damit eine geänderte libusb-Version mit beiden Programmen verbunden werden kann. Der Writer prüft die vom Helfer bestätigte ROM-Serienkennung erneut am gewählten Gerät; eine feste private Kennung ist nicht enthalten. Ein neues Binary benötigt anschließend eine neue Sicherheitsprüfung und einen neuen SHA-256-Pin im Helfer. Diese Beigabe wurde ohne Gerät geprüft; ein echter Flash- und Rücklesetest steht aus.

First-install source packaging note: the protected-writer executable is not included here. The SDK archive omits its public demonstration private.pem key. The native-kit manifest records this adjusted archive; libusb source and relink objects remain unchanged.
