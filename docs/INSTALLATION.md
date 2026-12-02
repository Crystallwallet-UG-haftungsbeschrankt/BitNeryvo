# Firmware installation and recovery

We use signed USB updates for **1.2.3-RC3** (`FW1.2.3-RC3-ReceiveQR-Single-USB-E9`) on our provisioned RP2350 reference device. It uses the Legacy PT0 flash layout and our matching verification key. microSD supports public wallet export. The R5-A/B recovery profile is disabled in this build.

## Device compatibility

We have no public firmware download or supported first-time installer for a factory-new board. Provisioning sets the trust key and security configuration. A volatile RAM test on an unsigned board does not establish that the board enforces Secure Boot.

For an update on a provisioned device, match the module, flash layout and security profile to the signed image. Verify its signature with the trusted verification key and compare its checksum with the release manifest. Check the intended flash region before writing and compare its full contents with the signed image after transfer.

## First boot and recovery

Starting the new image can permanently raise the RP2350's minimum rollback level. Secure Boot can then reject an older signed image, even through BOOTSEL. Our RC3 image targets E9. See our [device test results](TESTING.md) for the last measured level.

Firmware recovery requires an eligible image for the device's profile. Wallet recovery depends on your own complete backup, including the correct BIP39 passphrase if you use one. Verify the recovery process before relying on the device for funds.
