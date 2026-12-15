# Hank · Phase 2A.2 artwork approval

**[B.png](B.png) is Hank’s definitive standing sprite for all subsequent development.**
Use [B-source.png](B-source.png) as the HQ animation master and
[HANKB.TGA](HANKB.TGA) as the indexed standing reference and palette source.
The artwork was approved from commit `c4ee340fdbd06fc739cf64f962ffc5eeebbbaa1a`.
This approval covers artwork only.

[C.png](C.png), [C-source.png](C-source.png) and HANKC.TGA are experimental
references only. Do not use C in gameplay. A and the original conversion are
historical studies. The legacy directory name remains for link stability.

## Standing reference and animation settings

- The right-facing sprite measures **58 × 88 px**, including the fedora.
  The indexed texture measures **64 × 88 px** with three transparent columns
  on each side. The bottom occupied row is 87 (zero-based). Match the standing
  scale and planted sole line across poses. Allow the silhouette to change
  naturally during motion instead of fitting every pose to 88 px.
- For the 1131 × 1391 master, find the bounding box at alpha ≥ 128.
  The crop runs from (98, 7) to (994, 1374), excluding the latter corner.
  Crop the original RGBA pixels, preserving partial alpha. Premultiply alpha,
  resize once with Lanczos to height 88 and proportional width rounded to 58,
  then unpremultiply. Set alpha below 128 to transparent and the rest to opaque.
- Reuse the fixed Hank palette in HANKB.TGA, bytes 18–785 inclusive.
  The 256 BGR24 entries encode RGB555 colors expanded by bit replication.
  The original palette fit used 253 RGB clusters across the three native
  candidates. Reuse the stored entries in order for every frame to prevent
  color shifts. Match opaque pixels to the nearest RGB entry by squared
  Euclidean distance without dithering. Raw index 0 is transparent,
  1–253 are opaque and 254–255 are reserved.
- Store 8-bit indexed textures bottom-up with widths padded to multiples
  of eight. Decoding HANKB.TGA with index 0 transparent and trimming the
  side padding must reproduce B.png pixel for pixel.

## Integrity

SHA-256 of the 768 palette bytes is
`52ed1106b4b9d88f7dd81e7dc8bc725ef8a7b81bcf998fc56fd186e0d65761f4`.

```text
5f5e47586c3dd60a5b7f4393f1fadebacadd29664db4f8647ac97c3e7fe55e1e  B.png
933e78d796503ed0752d5dd7504028fd316ca12bb8ae55846d5ac04d3a7b7d3f  B-source.png
bbd7a81b98b81b9e6b1876e8b2abd4eb750836bba9ed1919af4b25895b285f48  HANKB.TGA
d9aa5965d70cd5eeed4c75c4f09359096dfed9691f36dd131197d6c2b7f49879  C.png
3c08e83ebe192e0898c3cae057d059200da98b82b74d78e17a3ddcbe6c75236e  C-source.png
01aa76146cad4c08139bc170dce124b2efb0b17c915bb9ca9328afc754e00453  HANKC.TGA
```
