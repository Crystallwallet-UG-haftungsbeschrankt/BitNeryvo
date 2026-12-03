# RC4 USB firmware updater for Windows

Our updater installs BitNeryvo 1.2.3-RC4/E10 on compatible, provisioned wallets with Secure Boot, debug access locked and the Legacy PT0 layout. It uses USB BOOTSEL. A blank DIY board needs separate provisioning.

1. Extract the firmware ZIP. Open the app and select the file `C-PRODUCTION.signed.uf2`. The app shows step-by-step instructions in German or English.
2. Connect the wallet in BOOTSEL and run the package and device checks. Compare the displayed device identifier, current rollback level and target E10.
3. Enter the confirmation shown for that device to start the transfer. Keep USB connected until the app reports the result.

The app checks the firmware signature, its trusted signing key, the authenticated RC4 image digest and the device security configuration. It checks the package and device again before writing. Success requires a full readback of the firmware area. The wallet stays in BOOTSEL after the transfer. The first normal start can permanently raise the minimum firmware level to E10.

## Run or build the app

From `helpers/windows` with the project's Windows x64 Python 3.14.10 environment, install the pinned dependencies in `requirements-update-runtime.txt`. Run the app with `python -m update_helper.main`. Run its offline tests with `python -m unittest discover -s tests -p "test_update*.py"` and `python -m unittest discover -s update_helper/tests`.

For a local Windows build, use `python packaging/build_update_check.py --out <new-directory> --local-reader <reader.exe> --local-writer <protected-writer.exe>`. The builder verifies both native tools against their pinned SHA-256 digests and runs a self-test on the packaged app. The public Windows ZIP includes the matching USB sources, build and relinking materials for libusb, and the applicable copyright and licence texts.
