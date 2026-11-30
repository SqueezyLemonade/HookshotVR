# Optional physical controls (draft)

This contribution brings the requester's Megaton Hammer, Lens of Truth gesture,
Iron Boots shortcut, swimming strokes and attached climbing experiments into
the source build. Each feature is **off by default** and has its own switch in
the VR menu's Controls page. The existing button mappings and action camera are
unchanged. The custom backflip camera, ocarina changes, shoulder item-selector
changes, shader warmups and graphics presets are not part of this contribution.

## Controls

| Switch | Action |
| --- | --- |
| Physical hammer | Select the owned hammer, then grip it with either hand. Grip near the visible shaft with the other hand for support. Release the support grip to return to one hand. |
| Lens gesture | With both hands empty, hold either trigger at your forehead and swipe downward. Repeat to deactivate. Both ages are supported; ownership and magic are checked. |
| Iron Boots shortcut | As adult Link with the boots owned, triple-tap physical right-controller B with the movement stick centered. The native boots state toggles without replacing the selected item. |
| Physical swimming | Empty hands, in the native swimming action: hold trigger during the power stroke and release during recovery. Pull backward to travel forward; pull downward to rise; push upward to descend. A downward swimming stroke also requests the native swim jump/dive input. The left stick remains available. |
| Physical climbing | After the game attaches Link to a climbable wall or ladder, grip and pull opposite the desired travel direction. A two-hand downward pull of about 7 cm triggers a 700 ms attached upward boost. Keep a grip held; release both grips to rearm. |

Climbing does **not** make arbitrary non-climbable walls grabbable. A boost does
not emit Jump; the native wall/ladder controller still decides attachment,
collision and reaching the top. Its local update step is temporarily accelerated,
using a private time-context copy and a 1/15 second step cap. Global time is not
changed. This can also accelerate climbing animation/transition timing and needs
careful testing at corners, ledges and ladder endpoints.

Swimming has bounded stroke input, drag, duplicate-sample handling and stale-pose
guards. Its vertical displacement is supplied to the native SwimMove collision
path, not written to Link's position. Vertical travel and dive transitions still
need validation across water areas and both ages. Iron Boots intentionally leave
the game's heavy-boots movement rules in control.

The hammer's shared render pose is used for both eyes and its hand targets.
The support grip follows the visible handle and stays latched until released.
One-handed angular drag is stronger than two-handed drag. Native ray queries
provide approximate head contact against static world surfaces; responses rotate
around the primary grip rather than dragging the player's hands through space.
Floor-impact sound/effect keys are attempted through native event lookups; missing
keys are tolerated, but correct sound/effect playback is not confirmed everywhere.

## Source integration

- `vr/items/hammer/`: authored pose, grip, native hammer actor/hit integration and
  static-world contact helpers. No model or game asset is included.
- `vr/body/hammer_render.inc`: shared hammer pose and rigid-model recognition;
  `arms_and_pose.inc` adds shaft-fitting finger poses.
- `vr/items/gear/gestures_host.c`: input requests and direct native Lens/boots
  calls, executed on the game's thread. Gameplay input does not call native code.
- `vr/input/`: movement policies, native action/held-object snapshots and scoped
  native movement hooks.
- `vr/vr_game_hooks.py`: instruction-guarded native movement hook sites for the
  supported game version. These replace the local experiment's cached-object
  wrappers; builders should perform their normal translation invalidation.

The native addresses, item names and capsule/model identities target the same
supported game build as the existing VR hooks. Hook instruction guards were
checked locally. An unsupported game update must not silently reuse these sites.

## Validation and limits

The clean source port passes Windows llvm-mingw syntax checks for the changed host,
input, menu and renderer translation units. The game-free physical-control
fixtures exercise hand poses, detached support release, inertia at multiple sample
rates, grip/trigger arming, Lens swipe timing, boots age/ownership checks, native
gear-call context preservation, stroke direction, duplicate/stale tracking,
wall-relative pulls and boost rearming without a Jump command.

Run the focused checks without a game dump:

```sh
python -I -B tests/test_vr_physical_controls.py --cxx clang++
```

Run the repository checks:

```sh
python -I -B tests/run_all.py
```

The requester has played successive local Windows prototypes. That does not
constitute an in-game test of this clean source port: the native movement hooks
were converted to the normal source-hook mechanism, options were added and
unrelated custom changes were removed. **This PR must remain a draft until that
combined source build has been tested.** No Linux game run or hardware performance
comparison has been performed for this port, and no FPS gain is claimed.

Before marking ready, test:

- Hammer: both primary hands, one/two hands, support release, corners/floor/walls,
  water, both eyes, ocarina priority and item-selector isolation.
- Lens: both ages, held-item exclusion, repeated on/off, no magic, tracking loss,
  and menu/cutscene exclusion.
- Boots: adult owned/unowned, child exclusion, equip/unequip on land and in water,
  switching from Hover Boots, and ordinary B jump/dialogue behavior.
- Swimming: surface and underwater, vertical strokes, actual dive behavior,
  release recovery, tracking loss, left-stick override and Iron Boots interactions.
- Climbing: walls and ladders, lateral pulls while turning the head, the upward
  boost, grip release, tracking loss, ledges and ladder endpoints.
- Record OS, headset/runtime, GPU/driver, area and results in tested configurations.

No game executable, DLL, image, lifted game C, ROM files, generated rig assets,
cache, personal save or settings file belongs in this contribution.

### Local check results

- Initial full suite: 828 passed, 65 failed, 58 skipped (Windows).
- The same 65 cases on unchanged upstream `266d31f`: 8 passed, 57 failed.
- Final tracked feature source, rerunning the 64 non-timeout cases: 8 passed,
  56 failed; every remaining failure also failed on unchanged upstream.
- `test_vbytes.py` exceeded the 180-second test timeout on both versions; it
  was not run a third time.
- Six focused physical-control fixtures pass, including the scoped native
  movement hooks and native gear calls. All seven affected host/menu/renderer
  translation units pass Windows llvm-mingw syntax checks.

The repository suite is **not green** in this environment. Remaining baseline
failures include Windows compiler-fixture compatibility and source-expectation
checks; this contribution does not change those unrelated systems. The first
run also encountered .NET reference-pack availability and untracked-new-file
packaging checks; those cases pass in the final recheck. No claim is made about
Linux compilation or a freshly translated in-headset source build.
