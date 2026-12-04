# Interface inputs for BitNeryvo 1.2.3-RC5

`NotoSans-Regular.ttf` and `NotoSans-Bold.ttf` are from
[`notofonts/noto-fonts`](https://github.com/notofonts/noto-fonts/tree/ffebf8c1ee449e544955a7e813c54f9b73848eac/hinted/ttf/NotoSans),
commit `ffebf8c1ee449e544955a7e813c54f9b73848eac`. They retain the SIL Open
Font License 1.1 in [`OFL.txt`](OFL.txt). Their SHA-256 values are pinned in
`generate_premium.py`.

The original boot, portrait and emblem PNGs are in `artwork/interface/` at the
repository root. They are CC BY 4.0 works of Crystallwallet UG
(haftungsbeschränkt) · TEDDYSOLUTIONS. See the artwork notices there.

The Sparrow icon is **not included** here. For a local RC5 build, provide the
original `src/main/resources/image/sparrow-icon.png` from the official
[`sparrowwallet/sparrow` repository](https://github.com/sparrowwallet/sparrow/blob/16e73ebc3244e3ac89aa1cd4f4a535cbe2dc0ea2/src/main/resources/image/sparrow-icon.png)
at commit `16e73ebc3244e3ac89aa1cd4f4a535cbe2dc0ea2`, SHA-256
`44522b198523f973316d339a8246bca2ef9a174d767bfedb551c952f63b57f44`.
The builder checks that hash and generates mixed UI headers only in its local
build copy. The documented permission covers the icon on the device's
**Sparrow Export** screen and images of that screen in product photos, on the
project website and in documentation. It does not establish a right for forks
to redistribute the icon as a standalone asset.

Generate with Python and Pillow 13.0.0 using `tools/generate_public_ui.py` in
an isolated source copy. `bw_premium_assets.h` and `bw_packed_visuals.h` must
remain local because they contain Sparrow pixels. Their Noto bitmap portions
retain the font's OFL terms, and the own artwork portions retain CC BY 4.0.
`brand_emblem_46x51.h` is rebuilt from the released emblem for a separate UI
profile. The RC5 device UI uses the verified premium and packed headers.
