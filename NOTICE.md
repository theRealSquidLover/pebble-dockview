# DockView: copyright and third-party notices

Copyright (C) 2026 theRealSquidLover

DockView is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License, version 3, as published by the Free
Software Foundation. It is distributed in the hope that it will be useful, but
WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE. See [LICENSE](LICENSE) for the full text.

Source code: https://github.com/theRealSquidLover/pebble-dockview

This covers every file in the repository, including those without a licence
header, except the material below.

## In the app

### Inconsolata Bold

Copyright 2006 The Inconsolata Project Authors
(https://github.com/cyrealtype/Inconsolata)

SIL Open Font License 1.1:
[Inconsolata-LICENSE.txt](resources/fonts/Inconsolata-LICENSE.txt)

### Noto Serif Bold

Copyright 2022 The Noto Project Authors
(https://github.com/notofonts/latin-greek-cyrillic)

SIL Open Font License 1.1:
[NotoSerif-LICENSE.txt](resources/fonts/NotoSerif-LICENSE.txt)

Noto is a trademark of Google LLC.

The repository has both font files unchanged except for their names. The app
contains only the digits and the colon, converted to Pebble's bitmap font
format; those bitmaps stay under the SIL Open Font License. The words "Mono" and
"Serif" on the phone settings page are outlines drawn from these fonts.

### Pebble SDK 4.44

Copyright 2024 Google LLC, and Core Devices LLC
(https://github.com/coredevices/PebbleOS)

Apache License 2.0: [Apache-2.0.txt](LICENSES/Apache-2.0.txt)

The app is linked with the SDK's `libpebble`, unchanged. The SDK itself is not
in the repository; `tools/setup.sh` downloads it.

## In the repository only

`wscript` is the SDK's default build script, changed as its header says. It
stays under the Apache License 2.0, copyright 2024 Google LLC.

## Used to build, not distributed

`tools/setup.sh` also downloads the Arm GCC toolchain and the Python packages in
`tools/requirements.txt` and `tools/sdk-requirements.txt`. None of their code is
in the repository or the app, and each keeps its own licence.
