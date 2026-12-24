# Third-party notices

3DSML/YACM may incorporate compatible code ideas or source portions from the
following open-source Nintendo 3DS projects. Any directly ported source must
retain the applicable copyright and license text in the source tree.

## NSA

Source: https://github.com/tinaut1986/NSA

NSA is Copyright (C) 2015-2019 Steveice10 and is distributed under the MIT
License. NSA is a fork of FBI 2.6.1 and credits additional projects and assets
in its own README. This notice applies only to NSA source portions actually
ported into 3DSML; it does not grant rights to NSA artwork, fonts, sounds, or
other separately licensed dependencies.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## FBI

NSA is based on FBI 2.6.1 by Steveice10. Any FBI-derived source retained by a
future YACM port must preserve FBI's MIT notice and the relevant source
attribution. 3DSML does not copy FBI/NSA assets by default.

## Porting policy

- Port behavior and small compatible source units only when they fit 3DSML's
  modular C++ design and Original 3DS memory budget.
- Keep source-level copyright headers with directly ported code.
- Do not import NSA's fonts, banners, sounds, themes, or icons without checking
  their individual licenses and adding their notices here.
- Record substantial ports in `CHANGELOG.md` and release notes.


## quirc

Source: https://github.com/dlbeer/quirc

Copyright (C) 2010-2012 Daniel Beer. The QR recognition and decoding
implementation is distributed under the ISC license. The complete license
text is retained in `app/source/quirc/LICENSE`, and source files retain their
copyright headers.

## miniz

Source: https://github.com/richgel999/miniz

Copyright 2010-2014 Rich Geldreich and Tenacious Software LLC; additional
copyright holders are identified in the vendored source headers. miniz is
distributed under the MIT license. The complete license text is retained in
`app/source/miniz/LICENSE`, and source files retain their copyright headers.


## OpenDSP

Source: https://github.com/Cellenseres/OpenDSP

OpenDSP is an open-source replacement for the Nintendo 3DS DSP firmware,
written from scratch without Nintendo firmware code. 3DSML links OpenDSP
directly into the application and initializes it through its OpenDSP API;
it does not extract, install, or overwrite a console DSP firmware dump.

Copyright (c) 2026, Cellenseres. Licensed under the BSD 2-Clause License.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

The OpenDSP source is fetched at pinned commit
`7302b7a75719ccf7ef915547a0d2a41a9becc17b` during the build. Its own
third-party notices remain in that upstream source tree.
