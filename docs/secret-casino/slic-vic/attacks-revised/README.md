# Slic Vic · attack scale review

[Scale comparison](scale.png) · [Kick](kick.gif) · [Hit](hit.gif) · [Miss](miss.gif) · [Impact comparison](finals.png)

Each scale row begins with approved Candidate C. The previous isolated attack GIFs used the correct idle, verified by decoding and comparing RGBA pixels. The approved walk spans 96–98 px with some variation in thigh width and remains untouched. The older attacks exaggerated head, shoe and limb sizes.

New HQ action sheets were redrawn against Candidate C. Kick shares a 0.178 scale and smash a 0.149 scale across their respective source sheets. Both use premultiplied Lanczos and the original indexed palette. The impact variants share the same pose. The extended kick now spans 82 visible pixels instead of 103. Buck is positioned for the new reach in the casino previews. No gameplay or hitboxes are involved.

| Pose | Visible | Texture | Aligned bytes |
| --- | --- | --- | ---: |
| Initiate | 55 × 90 | 56 × 90 | 5,056 |
| Chamber | 38 × 91 | 40 × 91 | 3,648 |
| Extend | 82 × 90 | 88 × 90 | 7,936 |
| Recover | 39 × 91 | 40 × 91 | 3,648 |
| Windup | 66 × 96 | 72 × 96 | 6,912 |
| Swing | 93 × 83 | 96 × 83 | 7,968 |
| Shattered | 82 × 81 | 88 × 81 | 7,136 |
| Intact | 87 × 81 | 88 × 81 | 7,136 |

Character poses total 49,440 bytes. Reuse the four independent textures in ../attacks, totaling 4,992 bytes. Both swings use the trail. Only a hit displays beer spray, glass and flash. All previews retain the previous timings. Including the revised walk and standing pose, Vic would use 76,288 bytes, leaving 32,472 below the casino texture limit if these replace the older attacks.
