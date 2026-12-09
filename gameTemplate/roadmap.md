# Roadmap

## Next, in order

1. **GUI / menus:** run `gui_prompt.txt` to plan porting the Vulkan engine's
   GUI into `library/gui/`. Menus use that GUI architecture, not nodes or
   strategies.
2. **Game save file:** player choices such as resolution and full screen go
   in a save file, not `settings.cfg` (the Vulkan settings menu got this
   wrong). Add it with the GUI settings menu, then bind what its scripts need
   (the Vulkan `applybtn.as` uses `Settings.saveSettings`,
   `Settings.setFullScreen`, and `Device.changeResolution`).
3. **Strategy system:** owns and wires node trees (there is no `CNodeMgr`),
   propagates lights and cameras, and runs instance behavior and scripts,
   modeled on the WebGL/Vulkan `.strategy` design. Node XML goes in
   `data/objects/strategy/`.

## Deferred until needed

- Node physics (Box2D, as in the other engines), reparenting or removing
  children, swapping payloads, and render order beyond insertion order.
- The node stress test (50+ nodes) and a memory check have never been run.

## Related Amp threads

- Node system: https://ampcode.com/threads/T-019e7ea2-2534-7510-85cb-c3981e089fca
- Sound system (original): https://ampcode.com/threads/T-019e7968-91d3-7414-abbc-4efd2dfa272b
- Sound system (JavaScript features, phases 1–7): https://ampcode.com/threads/T-01a256d5-1317-714e-b72d-03f723d71563
- Window / engine setup: https://ampcode.com/threads/T-019e2984-b888-72d3-9afc-504a301e9821
- Build / launch setup: https://ampcode.com/threads/T-019e28b5-4fba-72ab-a524-221cd301ea12
- Windows build: https://ampcode.com/threads/T-019e2e58-c542-7436-bc41-3a51b4e128f3
- AngelScript port: https://ampcode.com/threads/T-01a25ab8-025a-76b8-b5b6-0db93fd04832
