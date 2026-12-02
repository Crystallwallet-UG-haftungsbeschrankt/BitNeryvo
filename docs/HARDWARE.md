# Hardware and enclosure

## Supported reference module

Our firmware targets the separately purchased **Waveshare RP2350-Touch-LCD-3.5**, using RP2350B and 16 MiB flash as specified by `board/bitneryvo_touch_lab.h`. Product markings and revisions can vary; check the module and pin assignment before assembly. Compatibility with every commercial revision has not been established. See the [manufacturer reference](https://www.waveshare.com/wiki/RP2350-Touch-LCD-3.5).

The Waveshare module is the manufacturer's design. The documented USB connection requires a data cable; charge-only cables do not carry data. The confirmed hardware description does not specify a battery, additional soldering or wiring, screw type or length, or a qualified print material and profile. Do not infer these from the enclosure files.

## Case revisions and fit

We publish two frames (R5/R6) and two rear covers (R3/R4), and physically fit-tested **all four parts** on our module. This confirms fit only for the tested assembly, not every module revision, print process or screw selection, and does not certify the complete device.

R5/R3 are the existing case revisions. R6 adds a short display support; R4 adds four screw supports. Their dimensions are nominal design values, not universal clearances or screw-length specifications. The supplied SCAD files add geometry to imported STL meshes; they are not the complete original parametric source. Original 3MF printer profiles are not included.

Case geometry is licensed under [CC BY 4.0](../LICENSES/CC-BY-4.0.txt); existing SCAD extension scripts remain under [Apache-2.0](../LICENSE). These licences cover the identified project files, not Waveshare hardware, third-party material, trademarks or unrelated media. See [case licensing](../hardware/case/LICENSING.md), [CAD review](CAD_REVIEW.md) and [third-party notices](../THIRD_PARTY_NOTICES.md).

## Assembly and use

Obtain the module separately and verify its revision. Print and inspect the parts using settings suitable for your printer and material; no universal print profile is specified. Fit the unpowered module without force. Check the display support, all screw positions, closure, buttons, USB and microSD access. Do not stress the display glass or use screw tension to compensate for a poor fit.

MicroSD supports public-file export in the production profile; it is **not** a firmware-update path. Firmware installation is separate and currently has no approved universal first-time installer for factory-new boards. See [installation](INSTALLATION.md).
