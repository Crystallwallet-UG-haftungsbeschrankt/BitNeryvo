# Hardware and enclosure

As of 2 December 2026. BitNeryvo uses a separately purchased Waveshare module. The module and its manufacturer documentation are not BitNeryvo's own design.

## Evidenced target hardware

The board header `board/bitneryvo_touch_lab.h` explicitly identifies **Waveshare RP2350-Touch-LCD-3.5**, selects RP2350B (`PICO_RP2350A=0`) and 16 MiB flash. Local hardware notes also use the designation “/-C”. This does not establish a specific PCB revision or equivalence of all commercial variants. Check the product markings, revision, assembly and pin assignment before a DIY build; there is no blanket approval of all revisions.

Manufacturer reference: [Waveshare RP2350-Touch-LCD-3.5](https://www.waveshare.com/wiki/RP2350-Touch-LCD-3.5). Linking does not transfer rights or demonstrate compatibility with future revisions.

## Bill-of-materials status

| Component | Status |
| --- | --- |
| Waveshare RP2350-Touch-LCD-3.5 touch module | Target module; confirm the specific revision before purchasing |
| USB-C data cable | Required for the documented USB setup; charge-only cables are unsuitable |
| Frame and rear cover | [Case files](../hardware/case/README.md), with revision-specific limits and CC BY 4.0 geometry licence |
| Four screw positions | Present in the model; screw type, thread, length and inserts are not sufficiently established |
| Print material | Original project names mention PETG; actual material and print parameters have not been physically verified |
| microSD | Public-file export exists in the production build; no implemented SD firmware-update path is claimed |
| Battery | Not established as part of the confirmed DIY setup |

Do not substitute unverified screw lengths, wiring or battery recommendations.

## CAD files and assembly

The original revisions are frame R5 and rear cover R3; the user confirmed the fit of their existing build. R6/R4 are **trial-fit designs**, without confirmed printing or physical installation. SCAD files import base STLs; an STL mesh is not the complete original parametric design. The package contains neutral STLs and extension scripts, without original 3MF printer profiles or local source paths.

R5/R3 were converted from binary to ASCII STL. Every normal and vertex was compared and preserved exactly. R6/R4 STL files are unchanged copies. Source hashes, STL structure and relative SCAD imports were checked. This is a package-integrity check, not a new physical fit test.

The module reference used during the earlier fit comparison is a community model by Matrix Mole / Lapenas Solutions (OTP Gadget, CC BY-SA 4.0), not official Waveshare CAD. That model and derived comparison scenes are not included. The case parts are documented as original project meshes plus newly constructed supports, without OTP case geometry. See [case licensing](../hardware/case/LICENSING.md), [CAD review](CAD_REVIEW.md) and [third-party notices](../THIRD_PARTY_NOTICES.md).

A fully validated assembly guide is not yet available. A trial fit requires a suitable printer/slicer, measuring tools and a tool appropriate to the confirmed screws. Fit the unpowered module without force. Do not stress the display glass, connectors or buttons. Verify installation heights, screws, USB/SD access and closure on the actual module. The available information does not call for additional soldering or wiring.

A construction-ready revision requires resolved rights, clean files, a precise bill of materials, documented print parameters and a successful physical fit test. Public file availability alone does not establish those conditions. Firmware installation is separate: [INSTALLATION](INSTALLATION.md).
