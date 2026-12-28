# Fonts

| File | Font | Licence | Source |
| --- | --- | --- | --- |
| `Inconsolata-Bold.ttf` | Inconsolata Bold | SIL OFL 1.1 | npm `@expo-google-fonts/inconsolata` 0.4.2, `700Bold/Inconsolata_700Bold.ttf` |
| `NotoSerif-Bold.ttf` | Noto Serif Bold | SIL OFL 1.1 | npm `@expo-google-fonts/noto-serif` 0.4.2, `700Bold/NotoSerif_700Bold.ttf` |

The packages were downloaded without npm and checked against the registry's
SHA-512 hashes. The files are renamed but not changed.

Only the digits and the colon go into the app, at two sizes per font: one for
each layout, chosen so that every digit is 43 pixels wide upright and 50
sideways. After changing a size in `package.json`, update `SIZES` in
`src/c/time_font.c`: `height` is the digit height at that size, and `top` is the
size minus that height.
