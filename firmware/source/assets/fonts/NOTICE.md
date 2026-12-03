# Noto Sans Mono bitmap font

The wallet UI's ASCII and German letter bitmaps in `bw_font_noto.h` were generated from the
official Noto Sans Mono Regular and Bold TTFs at repository commit
`ffebf8c1ee449e544955a7e813c54f9b73848eac`:

- https://github.com/notofonts/noto-fonts/blob/ffebf8c1ee449e544955a7e813c54f9b73848eac/hinted/ttf/NotoSansMono/NotoSansMono-Regular.ttf
  SHA-256 `d9e2b23d19f8230be7146f409a52b1d23117e635e28f2e2892cf91b7382f325b`.
- https://github.com/notofonts/noto-fonts/blob/ffebf8c1ee449e544955a7e813c54f9b73848eac/hinted/ttf/NotoSansMono/NotoSansMono-Bold.ttf
  SHA-256 `beb857bd799a114de7d5d90cc75cc69f4b6ee8d401f4ab20697e6f9719a66dfc`.

The upstream font is licensed under the SIL Open Font License 1.1; the full
license is included in `OFL.txt`. Only rendered monochrome ASCII glyphs plus äöüÄÖÜß are
compiled into firmware, at 12×18 and 8×13 cells. The pinned Windows GDI+
conversion script is `generate_noto_bitmap.ps1`. The original TTFs are kept
in the local `.cache/wallet-ui-font-source` workspace cache, not in firmware.
