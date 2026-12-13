# stb_image Update Plan

Replace the 2009 SOIL copy of stb_image (v1.16) with the current single-header
`stb_image.h` (v2.34, from nothings/stb on GitHub), so the engine loads
progressive JPEGs such as `data/textures/run/title_background-1600x900.jpg`.

## Why

- `library/soil/stb_image_aug.c` is stb_image 1.16. It rejects progressive
  JPEGs ("JPEG format not supported (progressive)"), so the run state's
  background fails with "Texture Load Error!".
- v2.34 reads progressive JPEGs and more PNG variants (16-bit, interlaced),
  and carries 15 years of decoder and security fixes.

## What uses SOIL today

- Only `managers/texturemanager.cpp`, which calls `stbi_load()` and
  `stbi_image_free()`. Both keep the same signatures in v2.34.
- Nothing uses SOIL's DDS/DXT loaders, `image_helper`, or `SOIL.h`.

## Decisions

- Delete all of `library/soil/`.
- The header goes in a new `library/stb/` folder.
- Downloaded the latest from GitHub (v2.34).
- Formats: JPEG, PNG, TGA, HDR, and BMP. stb_image is one header; each
  format is a decoder section compiled in by an `STBI_ONLY_*` define.
  `stbi_load()` converts HDR to 8-bit color, as the renderer needs.

## Phase 1: Swap in stb_image

Already done (uncommitted, not yet built):

- [x] Downloaded `library/stb/stb_image.h` v2.34.
- [x] `texturemanager.cpp` defines `STB_IMAGE_IMPLEMENTATION`,
  `STBI_ONLY_JPEG`, and `STBI_ONLY_PNG`, includes `<stb/stb_image.h>`, and
  adds `stbi_failure_reason()` to the "Unable to load texture" message.
- [x] `library/CMakeLists.txt` drops the three `soil/*.c` files and lists
  `stb` in place of `soil`.
- [x] `library/AGENTS.md` lists `stb/` in place of `soil/` as third-party
  code.

Remaining:

1. Add `STBI_ONLY_TGA`, `STBI_ONLY_HDR`, and `STBI_ONLY_BMP` beside the
   JPEG and PNG defines in `texturemanager.cpp`.
2. Delete `library/soil/`, all nine files: `SOIL.h`, `image_DXT.c`,
   `image_DXT.h`, `image_helper.c`, `image_helper.h`, `stb_image_aug.c`,
   `stb_image_aug.h`, `stbi_DDS_aug.h`, `stbi_DDS_aug_c.h`.
3. Add a line to `library/AGENTS.md` on texture loading: stb_image in
   `stb/`, the five formats, and that a new format needs its `STBI_ONLY_*`
   define in `texturemanager.cpp`.

## Testing

- Debug build from a clean CMake configure (the `soil` files leave the
  build), with no new warnings from engine code.
- Run the game: the startup screen, menus, and the run state's JPEG
  background all show correctly, with colors unchanged (stb returns RGBA;
  the existing RGBA to BGRA swap stays).
- Every texture in `data/textures/` still loads, and the logged load count
  doesn't change.
- Load a small TGA, HDR, and BMP once from a scratch test to confirm each
  decoder is built in; remove the scratch files afterward.
- Load a file in a format left out (such as a GIF) and check the error
  names the reason.
- Run once under AddressSanitizer to check the load and free paths.
- Howard's code review, then Howard commits.

## Suggestions

- A future speed-up: `stbi_load` could write BGRA directly to skip the swap
  loop, but that means editing third-party code, so leave it.

## Open questions

None.
