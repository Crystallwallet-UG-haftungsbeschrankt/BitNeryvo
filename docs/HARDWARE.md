# Hardware and enclosure

## Supported reference module

We use the **Waveshare RP2350-Touch-LCD-3.5** in our printed enclosure. Order the **standard version without case or camera**, Waveshare SKU **33894**. It has a 3.5-inch 320 × 480 touchscreen, an RP2350B and 16 MiB of flash. Check the module marking before assembly. [Manufacturer specifications](https://docs.waveshare.com/RP2350-Touch-LCD-3.5)

| Where to order | Module |
| --- | --- |
| [Waveshare official store](https://www.waveshare.com/product/rp2350-touch-lcd-3.5.htm) | Select **Standard Ver** (SKU **33894**). |
| [Amazon.de](https://www.amazon.de/dp/B0GQFWFBKP) | Standard module, ASIN **B0GQFWFBKP**. |

For the enclosure, we used **four M2 × 6 mm screws**. See [mounting screws and order links](../hardware/case/README.md#mounting-screws).

The Waveshare module is the manufacturer's design. The documented USB connection requires a data cable; charge-only cables do not carry data. The confirmed hardware description does not specify a battery, additional soldering or wiring, or a qualified print material and profile. Do not infer these from the enclosure files.

## Case revisions and fit

We publish two frames (R5/R6) and two rear covers (R3/R4), and physically fit-tested **all four parts** on our module. This confirms fit only for the tested assembly, not every module revision, print process or screw selection, and does not certify the complete device.

R5/R3 are the existing case revisions. R6 adds a short display support; R4 adds four screw supports. The dimensions in the case files are nominal. The supplied SCAD files add geometry to imported STL meshes; they are not the complete original parametric source. Original 3MF printer profiles are not included.

Case geometry is licensed under [CC BY 4.0](../LICENSES/CC-BY-4.0.txt); existing SCAD extension scripts remain under [Apache-2.0](../LICENSE). These licences cover the identified project files, not Waveshare hardware, third-party material, trademarks or unrelated media. See [case licensing](../hardware/case/LICENSING.md), [CAD review](CAD_REVIEW.md) and [third-party notices](../THIRD_PARTY_NOTICES.md).

## Assembly and use

1. Match the module to the standard version listed above. Print one frame and one rear cover at their nominal size in millimetres. See [case files and printing instructions](../hardware/case/README.md#printing-and-assembly).
2. With USB disconnected, seat the module in the frame. On R6, the short ledge supports the display edge beside the microSD slot. Lay the cover in place and line up all four screw holes. If the cover rocks or the display bends, remove the cover and check the fit.
3. Fit the four M2 × 6 mm screws from the outside of the cover. Check that the buttons move freely and that USB and microSD remain accessible.
4. Choose the [installation instructions for your starting hardware](INSTALLATION.md). Configured wallets accept the signed RC5 update over USB. A first installer for new modules is still awaiting hardware acceptance. On a working wallet, follow the [Sparrow export and signing guide](USER_NOTICE.md#export-and-signing) to check a receiving address on both displays.
