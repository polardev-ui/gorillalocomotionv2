# Gorilla Locomotion V2 for Unreal Engine — by Polar (@lmaopolar)

**Unreal Engine 5 port by Polar ([@lmaopolar](https://x.com/qwertypolar)).**
Arm-based VR movement (the Gorilla Tag locomotion): push off the ground and walls with your hands to run, climb and jump.

Ported from the open-source Unity [GorillaLocomotion](https://github.com/Another-Axiom/GorillaLocomotion) by Another Axiom (MIT). Both copyright notices are kept in [LICENSE](LICENSE). Please keep the credit to me, Polar (@lmaopolar), when you share or use this.

## What's included

| Unity (original) | Unreal (this plugin) |
|---|---|
| `GorillaLocomotion.Player` | `AGorillaPlayer` pawn, complete VR rig plus the locomotion |
| `GorillaLocomotion.Surface` | `UGorillaSurfaceComponent` (`SlipPercentage`) |
| `Rigidbody` on GorillaPlayer | Built-in velocity, gravity and head/body collision step |
| XR Rig + controllers | Camera locked to the HMD, `MotionController` Left/Right, floor tracking origin |
| `Player.Turn()` | `Turn()`, plus snap/smooth turn on the right thumbstick |
| — | `AGorillaGameMode`, `OnHandTouch` event (for tap sounds/haptics), `GetGorillaPlayer()` |

The algorithm is a line-by-line port of `Player.cs` (iterative sphere casts, surface slide, hand sticking, two-hand averaging, head anti-clip, velocity history, jump and unstick). All defaults match the original `Gorilla Rig` prefab, converted to centimetres (×100) and Z-up.

## Install (drag and drop)

Unreal has no `.unitypackage` format for code plugins, so this package ships with installers that do the same job:

- **Windows:** drag your `.uproject` file onto `Install (Windows - drag your .uproject onto me).bat`.
- **Mac:** double-click `Install (Mac).command` and pick your `.uproject`.
- **Manual:** copy the `GorillaLocomotion` folder into `YourProject/Plugins/`.

Then open the project and click **Yes** when Unreal asks to rebuild GorillaLocomotion. The project must be a **C++** UE 5.1+ project: to convert a Blueprint project, add any class via *Tools → New C++ Class*. The plugin turns on **OpenXR** and **Enhanced Input**.

## Quest / VR setup

1. *Project Settings → Engine → Input → Default Input Component Class* = `EnhancedInputComponent` (the UE5 default).
2. *Project Settings → Platforms → Android*: set up the Android SDK/NDK, set **Package for Meta Quest** = on, use arm64.
3. Turn on the **OculusXR / Meta XR** plugin if you want Meta-specific features (not required: OpenXR alone works on Quest).
4. Rendering: Mobile/Forward shading and Instanced Stereo (standard Quest settings).
5. Desktop testing: Quest Link or Air Link plus *Play → VR Preview*.

## Use it

- **Quickest:** *World Settings → GameMode Override* = `Gorilla Game Mode (by Polar)`, then place a Player Start.
- **Or:** drag `Gorilla Player (by Polar)` into the level (*Auto Possess = Player 0* is the default).
- For a custom look, make a Blueprint child of `AGorillaPlayer` and swap the hand follower meshes. Attach your gorilla arms to `LeftHandFollower` and `RightHandFollower`.

### Surfaces
Geometry must **block** the `Locomotion Channel` (default `WorldStatic`). For hand collision, the default `BlockAll` / `BlockAllDynamic` profiles work.
Add **Gorilla Surface** to an actor to change how slippery it is: `0` = sticky, `1` = ice.

### Key settings (Details panel → Gorilla)
| Setting | Default | Meaning |
|---|---|---|
| Max Jump Speed | 650 cm/s | Highest launch speed |
| Jump Multiplier | 1.1 | Launch boost |
| Velocity Limit | 40 cm/s | Least hand speed that launches you |
| Max Arm Length | 150 cm | Hands are clamped to this distance from the head |
| Velocity History Size | 8 | Number of frames averaged for the launch |
| Snap Turn Degrees / Smooth Turn | 45° / off | Right thumbstick |

## Notes
- Hand locomotion runs every rendered frame, right after the controllers update, so hands use the freshest pose with no extra frame of lag at 72, 80, 90 or 120 Hz.
- The body physics (gravity, velocity, collisions) is split into equal substeps of at most 1/360 s every frame (`Physics Substep Hz`). This keeps jumps and landings the same at any Quest refresh rate, with no fixed-step accumulator lag.
- `Max Frame Delta Time` (0.05 s) stops a hitch from flinging you through the map.
- Hands and the head use sphere sweeps that, like Unity, skip colliders they already overlap at the start.

---
Unreal port by **Polar — @lmaopolar**. Original Unity locomotion © 2021 Another Axiom (MIT).
