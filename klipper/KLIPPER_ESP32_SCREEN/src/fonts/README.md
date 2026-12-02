# Settings navigation font

`deck_bold_16.c` is a 16 px, 4 bpp ASCII subset generated from LVGL's
`tests/src/test_files/fonts/Montserrat-Bold.ttf` (weight 700), using
`lv_font_conv --size 16 --bpp 4 --format lvgl --range 0x20-0x7f --no-compress`.
It falls back to LVGL Montserrat 16 for interface symbols. The upstream
Montserrat SIL Open Font License is included in `OFL-Montserrat.txt`.

Arduino builds this source automatically; `tools/build_demo.py` includes it
in the same-source WASM build.
