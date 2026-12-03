# Waveshare source provenance

Board port references the official repository
<https://github.com/waveshareteam/RP2350-Touch-LCD-3.5>, `main` commit
`c82c14715b03e32ed1ccc57703ce079ba88e9b59` (checked 2026-11-06).
No original demo source files are vendored. `board/bw_board.c` adapts the
ST7796 register initialization sequence, pin constants, and FT6336U register
layout from the following files:

| Source under `examples/C/01_GUI/lib/` | SHA-256 |
| --- | --- |
| `Config/DEV_Config.h` | `343def3a76f520ec7d0a2c3f15106e37b37a6f86863beba24466bfd8c359c56c` |
| `LCD/LCD_3in5.c` | `b6eb89391b2809d79f36d3ecb4de5f690c6ea2cf07a58d278fe679ce275db2b5` |
| `Touch/FT6336U.h` | `f4869f27c04c1da19a0438ea7986376b82af75c750db068968c92f471d3fa60d` |
| `AXP2101/AXP2101.h` | `6785316034c46abd9d057a6295a8660a17e41e74b6f8d99a860299e2352aa0fb` |

The repository is licensed under Apache License 2.0. The individual Waveshare
`DEV_Config.h` and `FT6336U.h` files also carry the following permissive
notice, which is preserved here for their adapted pin and register definitions:

> Permission is hereby granted, free of charge, to any person obtaining a copy
> of this software and associated documentation files (the "Software"), to deal
> in the Software without restriction, including without limitation the rights
> to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
> copies of the Software, and to permit persons to whom the Software is
> furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in
> all copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
> IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
> FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
> AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
> LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
> OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
> THE SOFTWARE.

Repository license: <https://github.com/waveshareteam/RP2350-Touch-LCD-3.5/blob/c82c14715b03e32ed1ccc57703ce079ba88e9b59/LICENSE>
