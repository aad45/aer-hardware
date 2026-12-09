# Unity test dependency

Upstream: [ThrowTheSwitch/Unity v2.6.1](https://github.com/ThrowTheSwitch/Unity/tree/v2.6.1). The local header reports version 2.6.1. Source files were downloaded by the user before test integration and remain unchanged. The original license notice is preserved below; no separate license file is needed in this layout.

These checksums record the local vendored copy for reproducibility, not an independently verified upstream signature. Keep these files in Git. No nested checkout or configure-time network fetch is required. Preserve the MIT license when updating; review the upstream change and refresh this table deliberately.

| File | Source bytes | Local SHA-256 |
| --- | ---: | --- |
| `unity.c` | 80,805 | `b90e735a54cf3b3765ab6caa955d11a1488ee73d9c6152cdc98576c2d17cb871` |
| `unity.h` | 94,225 | `9db174d3c2c6424fd35c0980c5941d124c5ebb0f48e8172f997a2aa9554b64ea` |
| `unity_internals.h` | 97,587 | `fcd8b3f6b412ac0ab599547eb8a30b6d7f3f0af77aab31f7a1822a2a8fc9a2b2` |

Only host test targets link Unity. Source-file bytes are laptop/repository storage, not firmware flash usage.

## License notice

```text
The MIT License (MIT)

Copyright (c) 2007-25 Mike Karlesky, Mark VanderVoord, & Greg Williams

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
