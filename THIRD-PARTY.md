# Third-party components and assets

- JSON for Modern C++ 3.12.0, Niels Lohmann and contributors, MIT license. The copyright/SPDX notice is preserved inside `json.hpp`; the full license is included as `LICENSE.json.txt`. Source: https://github.com/nlohmann/json/tree/v3.12.0
- libwebp 1.6.0, The WebM Project authors, BSD 3-Clause license and patent grant. Complete source, copyright notices, license and patent grant are included in `vendor/libwebp`. The decoder and animation demuxer are statically linked into the executable. Source: https://chromium.googlesource.com/webm/libwebp/+/refs/tags/v1.6.0
- Twitch chat badges are downloaded from the original Twitch CDN URLs returned in public Twitch badge metadata. They remain the assets of their respective owners. They are cached in the user's local application data and are not bundled into this source archive or executable.
- Twitch, 7TV, BetterTTV and FrankerFaceZ emote images remain the assets of their respective owners. Production emote images are fetched from the providers' original CDNs and are not bundled. The optional test downloader obtains public fixtures from those same CDNs; it does not post chat messages.
- The cat silhouette was recreated from the image supplied by the user. `icons/gato-branco.svg` is the recreated white vector silhouette. `cat_logo.h` draws its original curves with native Direct2D geometry; `app.ico` contains 10 white, transparent raster sizes generated from the same vector geometry for the Windows executable icon.
- Close, minimize and expand controls use the original Lucide SVG paths. The SVG sources and their complete ISC/MIT notices are included in `icons/`. Native Direct2D draws those paths; no font glyph substitutes are used for these controls.
- The FFZ modifier flags, timings and keyframes were adapted from `src/modules/chat/emotes.js` in the FrankerFaceZ project, copyright 2016 Dan Salvato LLC, licensed under Apache-2.0. This application implements them in native C++/Direct2D and adapts the pixel filters to premultiplied BGRA. The complete license is in `LICENSE.ffz.txt`. Source: https://github.com/FrankerFaceZ/FrankerFaceZ/blob/master/src/modules/chat/emotes.js

The public metadata query used for anonymous badge lookup is not a supported third-party API. The last successful catalog is cached locally. No user credentials, OAuth access tokens, or client secrets are embedded in the application.

- Inter 4.1, The Inter Project Authors, SIL Open Font License 1.1. Original Regular and SemiBold TrueType faces are embedded in the EXE and loaded privately. Full license: `fonts/LICENSE.txt`. Source: https://github.com/rsms/inter/releases/tag/v4.1

