# Third-Party Licenses

This project's own source code is in `components/`, `sim/`, `tests/`, `tools/`, and `cmake/`.
It uses the third-party components below. Nothing from them is copied into this repository,
except the Montserrat font file and the generated LVGL font sources made from it.

| Component | Version | License | Distributed in this repo? |
|---|---|---|---|
| LVGL | v9.5.0 | MIT | No, downloaded by CMake FetchContent |
| QR Code generator (Project Nayuki), bundled in LVGL | as shipped in LVGL v9.5.0 | MIT | No, part of LVGL |
| cJSON | v1.7.18 | MIT | No, downloaded by CMake FetchContent |
| SDL2 | system package (2.x) | zlib | No, system package |
| Montserrat font | as shipped in LVGL (`scripts/built_in_font`) | SIL OFL 1.1 | Yes: `components/ui/editor/fonts/Montserrat-Medium.ttf`, `font_*_data.c`, license in `components/ui/editor/fonts/OFL.txt` |
| Voice clips | generated | see "Audio clips" below | Yes: `assets/audio/*.wav` |

Tools used only to generate assets (not linked, not distributed):
`edge-tts` (Python package, LGPL-3.0) and `ffmpeg`. Both are used by
`tools/make_clips.py`.

---

## LVGL (MIT)

```
MIT licence
Copyright (c) 2025 LVGL Kft

Permission is hereby granted, free of charge, to any person obtaining a copy of this
software and associated documentation files (the "Software"), to deal in the Software
without restriction, including without limitation the rights to use, copy, modify, merge,
publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons
to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or
substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE
FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
```

## QR Code generator library (MIT), bundled in LVGL as `lv_qrcode`

```
Copyright (c) Project Nayuki. (MIT License)
https://www.nayuki.io/page/qr-code-generator-library

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:
- The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.
- The Software is provided "as is", without warranty of any kind, express or
  implied, including but not limited to the warranties of merchantability,
  fitness for a particular purpose and noninfringement. In no event shall the
  authors or copyright holders be liable for any claim, damages or other
  liability, whether in an action of contract, tort or otherwise, arising from,
  out of or in connection with the Software or the use or other dealings in the
  Software.
```

## cJSON (MIT)

```
Copyright (c) 2009-2017 Dave Gamble and cJSON contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

## SDL2 (zlib)

```
Copyright (C) 1997-2021 Sam Lantinga <slouken@libsdl.org>

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

## Montserrat font (SIL Open Font License 1.1)

Copyright 2011 The Montserrat Project Authors (https://github.com/JulietaUla/Montserrat).
The full license text is in
[components/ui/editor/fonts/OFL.txt](components/ui/editor/fonts/OFL.txt).
The `font_*_data.c` files are bitmap subsets of this font, generated by LVGL Editor.

## Audio clips

The 19 clips in `assets/audio/` (`satu.wav` … `rupiah.wav`, `diterima.wav`) were produced
by `tools/make_clips.py`. It sends each word to Microsoft Edge's online neural
text-to-speech service (voice `id-ID-GadisNeural`) through the `edge-tts` package, then
trims and normalizes the result with ffmpeg. The speech output is subject to Microsoft's
terms for that service. The clips are included only so the emulator can be demonstrated.
To replace them with your own recordings, run
`python tools/make_clips.py --from <folder-with-recordings>`.
