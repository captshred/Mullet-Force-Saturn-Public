> Historical audit only. The phase loading plan is superseded by the [single-load plan](../deploy/README.md).

# Brion • Saturn residency decision

Audit of 7d3c9ea5529d31adc27f48668d354ea84746ecfa. Keep the six approved punch drawings and every walk and run pose. Continue authoring at full quality. **Conditional fit for a phase cache. No evidence yet for stall-free streaming on hardware.** No game or engine changes.

## Measured assets

8-bit indexed payloads. Strip only transparent margins, round width up to eight and each allocation to 32 bytes. All 37 TGAs share the standing palette. The CSV lists every source. Exact equality includes dimensions and every cropped pixel.

| Set | Files | Full | Cropped | New unique cropped | Estimated literal spans |
|---|---:|---:|---:|---:|---:|
| Standing B |1|6528|6528|6528|4144|
| Breathing |6|39936|39616|33088|25154|
| Walk |12|112128|88800|88800|53900|
| Run |12|122112|86720|86720|50523|
| Heavy punch |6|69888|46144|46144|27846|
| Total |37|350592|267808|261280|161567|

BR102 and BI00 share one image with different canvas offsets. No other whole-image duplicates. Even unique crops exceed the retired-bank allowance by 68,712 bytes. A row split after 52 idle lines costs 23,296 bytes for seven pieces, saving 16,320 vs cropped idle at the cost of a seam and extra command. Prefer whole idle initially. A fixed 8×8 dictionary found 2,533 distinct nonempty blocks (162,112 bytes before maps). Use only for CPU-side reconstruction if needed. Individual tile definitions would exceed the engine limit. Independent zlib-9 tests gave 141,223 bytes across all files and 88,879 as one stream. Whole-stream decompression is unsuitable for random attacks. Span estimates count nonzero pixels plus three bytes per run (16-bit destination, 8-bit length, split at 255-byte boundaries). Validate decoder time and actual packed lengths before adoption. Metadata is budgeted separately.

## Projected complete bank

Stress case, not a request to redraw existing art. Budget 12 distinct body poses per future group, initially 9,216 bytes each (largest approved crop). A body may grow to 12,288 bytes in the proposed slots.

| Future groups | Poses | Planning bytes |
|---|---:|---:|
| Grab, belly charge, ground slam |36|331776|
| Hurt, stagger/kneeling defeat |24|221184|
| Wing deployment, ignition/ascent, hover |36|331776|
| Aerial dive, impact, landing/recovery |36|331776|
| Wing retraction, final escape |24|221184|

156 new plus 36 distinct approved = 192 bodies. With 16 wing pieces and eight effects this is 216 definitions, 1,729,696 bytes (2,208,928 if all new bodies reach the ceiling). With heroes that would require 357 definitions. An unsplit 160×112 winged silhouette alone needs 17,920 bytes. Preserve folded packs in the original poses. Only separate deployed hardware at real occlusion boundaries. Plan eight pairs of 48×32 wings, reusing reverse angles for retraction where pixel-identical, plus four 16×32 flames and four 32×32 smoke cells. Flip only symmetric parts. Keep unique rotations and hand-painted occlusions. If components exceed the estimate, spend reserve or page mechanical sets between phases. Never shrink art to force a fit.

## Proposed VDP1 peak

The existing rooftop still holds 436,480 bytes and 182 IDs. Only 22,008 bytes and 73 IDs are currently unused. At a future blackout restore burn colors, retire the casino suffix after three clean syncs and completed-draw fence, verify the prefix and palette, then reuse Hank CRAM slot 3. Keep slot 5 free for burn. Restore banks on checkpoint or abort. The 48-cycle hybrid host fixture passed, including shared prefix and checkpoint restoration. It does not test a boss.

| Resident | Bytes | IDs |
|---|---:|---:|
| Shared heroes, UI, effects and existing shadow |265920|141|
| Idle including standing alias, punch |85760|12|
| Three body slots, current, queued, spare |36864|3|
| Two pinned interrupt entries for hurt and stagger |24576|2|
| Wings |24576|16|
| Thruster and smoke |6144|8|
| Peak |443840|182|
| Remaining of 458488 and 255 |14648|73|

Body slots can use fixed 112×108 (12,096 bytes plus slack) or tightly packed per-pose layouts with fenced descriptor updates. Verify Jo/SGL bookkeeping before choosing variable layouts. A 128×96 cell also fits. Tall or wide outliers need a separate component or larger slot. With two spare slots preloaded for the next action, retain the pinned interrupt first frames until their successors are ready. Zero upload for the punch itself. Sixteen-bit expansion would invalidate the budget. Definition count differs from draw commands. Allow one body, two wings, two jets, four smoke, shadow = ten draws vs documented SGL 1,761 and 2,048 physical command slots. Check total scene commands and fill time with both players.

## Work RAM and disc schedule

The existing build/game.map ends at 0x060BFE10. Linked region from 0x06004000 uses 769,552 bytes, leaving 496 before SGL. Together with the bottom 16,384 and upper 262,144 reserved, 1,048,080 bytes are accounted for. Heap reservations are already included. No new static staging. Even loader code needs offsetting link savings or a verified overlay. Future link map, stack and heap watermarks are release gates.

Use the existing 62,478-byte world heap only while the roof owns it (src/parallax.c). Its 2,700 reference counts need 5,400 bytes. Reserve 6,144 including alignment, then two 12,288-byte high-RAM DMA pages, 8,192 bytes directory/state and 16,384 bytes sector input. Peak 55,296 within that allocation, leaving 7,182. Use a bounded reader instead of overlapping the ordinary 65,540-byte loader buffer. Finish background loading first. Invalidate all pages before stairs, restart, boot or exterior reload. Never share Noah's DMA scratch. This overlay is proposed, not allocated.

Low RAM, exclusive ends from src/parallax.h, src/noah_run.h and generated headers:

| Address interval | Bytes | Use |
|---|---:|---|
| 200000–240000 |262144|Conservatively unclaimed until ownership verified|
| 240000–254500 |83200|Both hero run caches|
| 254500–25A7CE |25294|Leave clear|
| 25A7CE–25F800 |20530|World slots|
| 25F800–2D5B00 |484096|Proposed rooftop-only animation cache|
| 2D5B00–300000 |173312|ROOF.BIN|

Base peak named allocations 761,138 bytes. The casino and boot address ranges overlap the proposed cache at other times. Do not add the earlier 309,120-byte casino saving again. Gate cache lifetime on room ownership.

Ground phase holds walk and run (104,423 span bytes) plus five future ground/reaction sets at 5,120 packed bytes per pose = 411,623, leaving 72,473. Load pinned textures separately through scratch. Air phase including deployment, ignition, hover, dive, impact, landing, retraction, escape and both reactions would need 614,400 at that rate. Two options:

1. Stay inside 484,096 by budgeting seven sets (430,080) for deployment through landing including hurt, with stagger, retraction and escape in an exit pack. This requires explicit safe phase boundaries and no immediate missing attacks. Preload any interrupt that can occur across a boundary. Do not start a disc read on hit. If immediate interrupts or repeated phase switches are required this partition alone fails.
2. Prefer verifying an extra 196,608 bytes at 210000–240000 (SDK, sound, CD, boot and checkpoint canaries required). Peak named low RAM 957,746. Combined 680,704 holds all ten flight and reaction groups with 66,304 spare. Ground and air still require a transition. One-load combat requires all 156 future bodies to average at most 3,694 packed bytes after walk/run, before further overhead. Current independent compression is not proof of that target. Benchmark group-local keyframes plus lossless patches, offline reconstruction equality and worst-case decode first.

At nominal 2× CD 307,200 bytes/s, 614,400 bytes alone takes 2 s plus seek and filesystem costs. Use contiguous packs at blackout or a measured scripted transition only. Check actual audio transport before any concurrent read. If continuous combat and audio cannot tolerate that boundary, require a verified one-load pack or reconsider residency. No per-pose CD access.

## Frame deadlines

Follow the existing Noah path in src/noah_run.h. Prepare low RAM to inactive high RAM ahead of time, serialize with both heroes, suspend automatic restart and check EDSR completion, transfer only into a retired slot, wait for DMA and publish the descriptor before the next list. Restore PTMR on every exit. Skip unsafe writes. A missed deadline is a failed test, even if holding the last image masks tearing. Keep hit timing synchronized.

60 Hz gives 16.67 ms, about 477k SH-2 cycles at 28.6 MHz. Walk at ten changes/s needs at most 82,560 cropped bytes/s and run at fifteen needs 132,480. At a 12,288-byte ceiling every three ticks budget 245,760 bytes/s or 4,096 per tick staged in advance. Fixed full-slot upload every tick would be 737,280 bytes/s. Two simultaneous hero refreshes add 10,208 + 10,592. Worst combined burst 33,088 bytes, 1.985 MB/s if repeated every tick. At illustrative effective 5/10/20 MB/s the DMA portion alone takes 6.62/3.31/1.65 ms. A 2 ms transfer window requires 16.54 MB/s. These are required rates and scenarios, not measured Saturn throughput. Low-RAM reads, clearing transparent rows, SH-2 decoding, contention, fence and raster time are additional. The roof also CPU-writes 64 bytes per missed tile plus map updates and up to eight speculative tiles.

Prequeue two poses during telegraphs. Spread whole-row transfers across available frames, prioritizing heroes and avoiding VDP1 reads of incomplete slots. At 10 MB/s a single 4 KiB chunk takes 0.41 ms before overhead. Test NTSC hardware with two running players, camera reversals, simultaneous changes, hits mid-dive, full effects, pause and checkpoint loops. Log longest decode, fence, DMA, draw completion, missed vsyncs, stale frames, CD requests, stack and heap lows. Require zero missed deadlines or in-combat reads and target at least 2 ms worst-frame spare over sustained runs. Hardware, emulator, future decoder and complete bank remain untested.

## Post-audit check against the next preview

The unapproved grab has 12 distinct poses. Cropped total 110,304 bytes vs 110,592 forecast. Largest 9,792 vs 12,288 slot. Span estimate 60,939 vs 61,440 target. This is close enough to require actual pack checks for every new group. It is excluded from approved totals. Reproduce the approved inventory by running audit.py from repository root. It reads only the indexed masters and writes poses.csv one directory above the checkout.
