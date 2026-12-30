# Brion • Approved mechanical deployment and continuous encounter budget

[Deployment](Deploy.gif) · [320 × 240 rooftop mockup](Rooftop.gif) · [Native strip](Strip.png) · [Contact sheet](Frames.png) · [Measurements](Measurements.txt)

The private brionfullsprite.png provides the folded deployment stance and the left and right striped wing panels. Each rigid plate travels on a sliding root and pivots behind the same planted body. The tips emerge from concealment, rise beyond the locked angle and settle. No launch or thrust yet. The GIF resets to show deployment again. Its cut is not a proposed retraction. Reverse the mechanical poses with independent timing for retraction. Use the locked pose as the launch handoff and folded pose for ground returns. Verify those transitions as the adjoining animations are drawn.

All 12 distinct masters are 208 × 110, anchor (104,110), 102 visible pixels tall, with the approved BR102 palette. The roof shadow is separate. Use node tools/brion-deploy.cjs to regenerate proofs, optionally supplying the private source path to rebuild indexed TGAs. Use node tools/brion-residency.cjs to reproduce measurements from the repo root. Requires Node, ImageMagick 7 and DejaVu Sans. GIF colors are for review. PNG and indexed masters are authoritative.

## Measured storage

8-bit indexed textures, widths rounded up to 8 and allocations to 32 bytes. The table excludes grab entirely. BR102 shares BI00 after transparent trimming. No other equal full canvases were found in the five groups. Charge reuses run. All twelve walk and run poses and the six approved punch poses remain intact.

| Group | Poses | Full bytes | Cropped bytes | Independent raw DEFLATE | Smaller of independent or group-key XOR per pose |
|---|---:|---:|---:|---:|---:|
| Idle |6|39,936|39,616|22,912|14,936|
| Walk |12|112,128|88,800|46,815|46,815|
| Run |12|122,112|86,720|44,614|44,614|
| Punch |6|69,888|46,144|24,553|24,553|
| Deployment |12|274,560|182,880|84,381|28,446|

Measurements.txt lists every deployment pose with aligned crop bytes, chosen compressed size and the two change rectangles relative to the folded pose. Those rectangles need overwrite semantics including transparent clears. A transparent overlay directly over the folded pose fails at some edge pixels. Instead retain only pixels identical across all twelve frames. The invariant body costs 9,792 and pairs of overlays cost 95,104 total, 10,624 maximum per pair. Recomposition verified byte for byte. Total 104,896 vs 182,880 cropped, saving 77,984. The largest single unsplit crop is 20,416. The independent overlay streams total 31,186 bytes. Budget these in place of the smaller XOR result for random access. Compression figures are host probes, without a Saturn decoder or runtime overhead. All round trips are lossless.

## One preload, no combat reads

All choices remain available throughout. During the existing elevator blackout load the roof, drain the casino suffix with the established sync and completion fences, retain shared hero assets and validate palette ownership. Place pinned images directly into VDP1 and preload one contiguous resident pack. Finish before fade-in. No attack selection, aerial transition, landing or escape may initiate disc access or evict a required source. Discard the pack only on leaving the encounter. No extra RAM, phase banks or cartridge assumed.

| Low WRAM at 0x25F800–0x2D5B00 exclusive | Bytes |
|---|---:|
| Measured independent walk and run streams |91,429|
| Measured deployment overlays including reverse reuse |31,186|
| Projected launch, hover, dive, impact, landing, 12 each at 5,000 average including moving hardware |300,000|
| Projected hurt 4, stagger/kneel 6, ordinary slam 4 at 3,400 average |47,600|
| Directory, alignment and pack allowance |8,192|
| Total |478,407|
| Remaining of 484,096 |5,689|

122 distinct planned poses including the 48 measured. Escape reuses launch and hover with flight path changes, retraction reuses deployment. No separate charge or grab assets. Render thrust and smoke from pinned effects. If perspective requires custom mechanical angles include them in the corresponding group's measured cost. The remaining 60 flight drawings must average at most 5,094 bytes given the other estimates. At 6,000 each the pack exceeds capacity by 54,311. This is a target, not a proven fit. Recheck with each group. Prefer shared machinery, exact deduplication and local residuals before considering secondary ground reductions. Require comparison GIFs and approval before any reduction. Preserve masters.

## Proposed peak during simultaneous two-player combat

| VDP1 allocation | Bytes | Definition ceiling |
|---|---:|---:|
| Existing shared prefix |265,920|141|
| Idle and punch pinned |85,760|12|
| Invariant deployment body |9,792|1|
| Three 20,480-byte slots, up to three parts each |61,440|9|
| Two immediate reaction entries, 12,288 each |24,576|2|
| Four 16 × 32 flames and four 32 × 32 smoke cells |6,144|8|
| Peak |453,632|173|
| Remaining of 458,488 and 255 |4,856|82|

Reserve current, queued and spare slots. A split flight slot targets a 12,288-byte body and 8,192 of wings, or a single crop up to 20,480. For deployment only the overlay pair moves. Pinned reaction entries conservatively duplicate packed sources. Exact slot descriptor rebinding needs validation. This is not a claim that current Jo allocation supports arbitrary dimensions in place.

Named low WRAM peak 761,138 including the entire cache, 83,200 hero cache, 20,530 slots and 173,312 roof. No use of the lower unverified area. High RAM map still leaves only 496 bytes of linked space. Future code must recover link space. Proposed rooftop-only reuse inside the existing 62,478-byte world heap reserves 6,144 for references, two 12,288 staging pages, 22,880 output/history for a deployment canvas and 8,192 decoder/control bytes (61,792 total). Reuse decoder workspace during preload for sector input when inactive. Do not overwrite active world references. A bounded decoder must fit this allocation, using output as history. Host zlib is a sizing reference only. Larger canvases must be encoded in independent pieces. Validate heap and stack peaks, boot and restart ownership before integration.

The 478,407-byte pack alone takes at least 1.56 s at nominal 300 KiB/s. Including the roof and 126,272 pinned bytes at raw size gives about 2.53 s before seeks and decode. Measure against the actual elevator load window. No assurance of unchanged blackout duration yet.

At 60 Hz and three ticks per change, deployment peaks at 212,480 bytes/s, a full flight slot at 409,600 bytes/s. Spread a full slot across three safe transfer windows of about 6,827 bytes. Both hero updates can add 20,800 bytes in one tick. A combined 27,627-byte burst needs 13.82 MB/s for a 2 ms window, excluding CPU and fence time. Schedule through separate high-RAM pages, respect the existing Noah draw-complete fence and DMA arbitration, and publish only complete descriptors. Prequeue while pinned entries play. Test unpredictable reversals, interrupts, scrolling, pause, two runners and simultaneous effects. Require zero missed deadlines, stale poses or in-combat reads. No Saturn, emulator or decoder timing tests have been performed. No runtime changes.
