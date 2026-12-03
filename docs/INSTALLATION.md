# Firmware installation and recovery

Our **1.2.3-RC4 DIY** profile uses the Legacy PT0 flash layout and USB firmware updates. The microSD slot supports public wallet export.

## Device compatibility

The DIY profile reads each board's public chip identifier from the ROM. It also checks the supported RP2350B revision, ROM version, flash and partitions. The persistent wallet requires a board provisioned for Secure Boot with debug access locked. A factory-new module still needs that setup. The current download is a source archive.

For an update on a provisioned device, match the module, flash layout and security profile to the signed image. Verify its signature with the trusted verification key and compare its checksum with the release manifest. Check the intended flash region before writing and compare its full contents with the signed image after transfer.

## First boot and recovery

A signed firmware image can permanently raise the RP2350's minimum rollback level on first boot. Our signed RC3 reference image targets E9 and accepts only our enrolled reference wallet. The RC4 source release makes no change to any board's rollback counter. See our [device test results](TESTING.md).

Firmware recovery requires an eligible image for the device's profile. Wallet recovery depends on your own complete backup, including the correct BIP39 passphrase if you use one. Verify the recovery process before relying on the device for funds.
