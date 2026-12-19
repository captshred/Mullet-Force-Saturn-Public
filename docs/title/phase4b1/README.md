# Phase 4B.1 · Animated title study

[HQ](hq.gif) · [Native](native.gif) · [4×](4x.gif) · [Four native frames](strip.png)

Preview only. The Phase 4A.1 game still displays a static logo and plays the theme once. No emulator or hardware validation was performed.

The fixed foreground comes from the 1678 × 754 crop of the flameless master. A single silhouette protects the dark bevels and metallic highlights. Each 724 × 543 sheet cell uses the same crop, in reading order. Warm and blue masks plus inter-frame differences isolate fire, electrical arcs and their bright cores. The sheet lettering and prompt are discarded. The taller flame envelope fits inside the old 304 × 147 display area by reducing the metal width to 256 pixels. The original 104 × 14 prompt remains at (108,192).

The four poses take 500 ms. GIF centisecond timing alternates 130 and 120 ms. Two cycles span the independent one-second prompt blink. The sixth pose interval splits at 670 ms to switch the prompt off. The strip holds the prompt on. HQ uses 800 × 600 with the high-resolution foreground. Native uses decoded RGB555 artwork at 320 × 240. The GIFs use fixed palettes. The 1280 × 960 GIF repeats each native GIF pixel exactly 4 × 4.

## Proposed VDP1 layout

The separate transparent fire and electric PNGs share a 256 × 147 canvas at (32,21). Composite them behind metal.png. The standalone preview.rgb555 packs the metal once followed by four cropped combined effects. Each entry uses big-endian words with red in bits 0–4, green 5–9, blue 10–14, bit 15 set for opaque pixels and zero for transparent. Offsets are in bytes, aligned to 32. Screen positions are top left.

| Layer | Offset | Position | Size | Bytes |
|---|---:|---|---|---:|
| Metal | 0 | 32,53 | 256 × 115 | 58,880 |
| Top left | 58,880 | 32,38 | 256 × 124 | 63,488 |
| Top right | 122,368 | 32,23 | 256 × 139 | 71,168 |
| Bottom left | 193,536 | 32,31 | 256 × 131 | 67,072 |
| Bottom right | 260,608 | 32,30 | 256 × 132 | 67,584 |

All four effects resident would use 328,192 bytes plus the existing 2,912-byte prompt. Total 331,104 bytes, up 238,816 over Phase 4A.1. Six definitions including prompt, up four. Draw one effect behind the metal and blink the prompt independently. Direct color requires no palette. This is a VDP1 estimate only. The current combined title package would exceed its low WRAM staging area if expanded in place. A future implementation would need separate staged transfers and title-only cleanup.

Basic checks verified constant metal pixels in the decoded HQ and native GIFs, exact nearest-neighbor replication, loop timing, independent prompt visibility and strip reconstruction from transparent layers. The electric layer's horizontal center moves from x≈78 to 94, 110 and 135 within the effect canvas. The source masters remain private.
