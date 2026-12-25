# RC5/E11 USB firmware updater for Windows

Our updater checks the signed RC5 image and the configuration of an existing wallet before the transfer. It checks both again before writing and compares the entire firmware area afterwards. The wallet stays in BOOTSEL. A normal boot can permanently raise the minimum firmware level to E11.

[Downloads](../../../docs/USER_NOTICE.md#downloads) · [Update and compatibility](../../../docs/INSTALLATION.md#rc5-update-on-an-already-provisioned-wallet) · [Readback and recovery](../../../docs/INSTALLATION.md#first-boot-and-recovery)

## Run or build the app

From `helpers/windows` in the Windows x64 Python 3.14.10 environment I run the following checks before starting the updater.

```powershell
python -m pip install --only-binary=:all: --require-hashes -r requirements-update-runtime.txt
python -m update_helper.main --self-test
python -m unittest discover -s tests -p "test_update*.py"
python -m unittest discover -s update_helper/tests
python -m update_helper.main
```

For a local Windows build I use `python packaging/build_update_check.py --out <new-directory> --local-reader <reader.exe> --local-writer <protected-writer.exe>`. The builder verifies both native tools against their pinned SHA-256 digests and runs a self-test on the packaged app. The public Windows ZIP includes the matching USB sources, build and relinking materials for libusb, and the applicable copyright and licence texts.
