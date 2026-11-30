# Attaching a skinned gorilla rig — by Polar (@lmaopolar)

This wires a skinned VR gorilla body (two arms that reach your tracked controllers) onto the `AGorillaPlayer` pawn.

Example model used here: **"Gorilla Tag Ik Rig" by wiz** (https://sketchfab.com/wizker), CC-BY-4.0.
That license requires attribution — keep a credit to **wiz (sketchfab.com/wizker)** in your project/credits. Any FBX/GLB rig with a `torso` + `upper_arm/forearm/hand .L/.R` skeleton works the same way.

## 1. Import

1. Enable **Interchange glTF** (on by default in UE 5.2+) or the **glTF Importer** plugin.
2. Drag `gorilla_tag_ik_rig.glb` into `Content/`. Keep **Skeletal Mesh** ticked on import.
3. You get a Skeletal Mesh, a Skeleton, 3 materials (`GorillaTagColor`, `Face`, `Chest`) and textures.

## 2. Put the body on the pawn

Make a Blueprint child of `AGorillaPlayer` (right-click the class → *Create Blueprint class based on GorillaPlayer*), open it, select the **BodyMesh** component, and set:
- **Skeletal Mesh** = the imported mesh.
- Use **Body Mesh Offset / Body Mesh Rotation Offset** (category *Gorilla > Rig*) to sit it under the camera. glTF imports Y-up, so a Z rotation of 90–180 usually squares it to face forward. Drop it roughly 20–40 cm below the head.

The body auto-follows the head yaw. It's hidden from your own camera (`bOwnerNoSee`) so you don't sit inside the face in first person. The placeholder hand spheres hide themselves once the body is doing the work — set **Hide Hand Spheres When Mesh Set** as you like.

## 3. Make the arms reach the controllers (Two-Bone IK)

1. Create an **Anim Blueprint** on the imported Skeleton. Set `BodyMesh`'s **Anim Class** to it.
2. In the AnimGraph add two **Two Bone IK** nodes (one per arm) before the output pose:
   - Left: IK Bone = `hand.L`, with `forearm.L` / `upper_arm.L` as the chain.
   - Right: IK Bone = `hand.R`, chain `forearm.R` / `upper_arm.R`.
   - Set **Effector Location Space = World Space**.
3. In the AnimGraph's **Event Graph**, each frame:
   - Cast the Anim Instance owner to `GorillaPlayer`.
   - Read `Get Left Hand World Position` / `Get Right Hand World Position` into variables.
   - Feed them to the matching Two Bone IK **Effector Location**.
   - Optionally feed `Get Left/Right Hand World Rotation` into a **Transform (Modify) Bone** on `hand.L/.R` (Rotation, World Space) so the palms aim right.
4. Joint targets (elbows): point them slightly out and back so the elbows bend naturally.

Now the arms follow your real hands while the hands still drive climbing and running through the locomotion system.

## 4. Fingers

This rig has finger bones per hand: `f_index_01/02/03`, `f_middle_01/02/03`, `thumb_01/02/03` (`.L` and `.R`). They import as part of the skeleton, so they're already rigged — they just need something to drive the curl.

**Grip-driven curl (recommended):**
1. Add a float `GripL` / `GripR` (0 = open, 1 = fist) to your Anim Blueprint, driven by the controller grip axis through Enhanced Input (map `OculusTouch_*_Grip_Axis`).
2. In the AnimGraph, after the IK, add **Modify (Transform) Bone** nodes — or a **Layered blend per bone** from an "open" pose to a "fist" pose — on each finger's `_02` joint, rotating around the curl axis by `Grip * MaxCurl`. One blend per hand covers all fingers at once and is cheapest on Quest.
3. Thumbs curl on a different axis than the fingers; give the thumb its own small offset.

**Simplest path:** author two hand poses (open / fist) as single-frame anim assets, then `Blend Poses by bool` or by the grip float. No per-bone math, and it reads clean on a mobile GPU.

Finger bone names to target:
`f_index_01_L` `f_index_02_L` `f_index_03_L` `f_middle_01_L` `f_middle_02_L` `f_middle_03_L` `thumb_01_L` `thumb_02_L` `thumb_03_L` (and the `_R` set).

## 5. Quick visual test (no IK)

Just want to see it stand there first? Do step 2 only and press **VR Preview**. The body appears and turns with you; the sphere hands keep tracking. Add the IK in step 3 when you want the arms to reach.

## Exposed functions (for the Anim BP)
| Function | Returns |
|---|---|
| `GetLeftHandWorldPosition` / `GetRightHandWorldPosition` | world position the hand rests at (after sticking) |
| `GetLeftHandWorldRotation` / `GetRightHandWorldRotation` | controller world rotation |
| `GetHeadWorldTransform` | HMD world transform |

---
Rig hookup by **Polar (@lmaopolar)**. Example model © wiz, CC-BY-4.0.

## 6. The test map

Drop **Gorilla Playground (by Polar)** into the level next to your Player Start. It builds an original climbing course at edit time (regenerate by changing **Random Seed**):
- a ground ring with a low boundary wall
- several climbable towers of stacked blocks with platforms on top
- floating platforms to jump between (some marked slick via Gorilla Surface)
- a quarter-pipe to run up

Assign optional **Ground / Climb / Slick** materials for readability. Everything blocks the locomotion channel, so you can climb and brachiate on all of it immediately. Tune the movement feel on the pawn (Max Jump Speed, Jump Multiplier, Velocity Limit) to taste — the defaults already match the open-source locomotion.
