# Vectors wanted by stage 11

Collected for one bulk build of `blood_vectors` by the orchestrator. No role builds C++ on its own.

| Section | What | Why |
|---|---|---|
| drawn actors (T650) | calls of `DrawActorSprite` and boxes with mirror images, blur, translucency, elevation and vfx | no vectors, values come from reading |
| paper dolls (T652) | both pictures and the palette | the same |
| scripted animations (T615) | `DrawingRegion` per step, the count of draws per animation, a sound that keeps playing | the same |
| D860 to D862, D864 to D866, D870 to D874 | a run for each that shows the C++ side | a difference stays on the list only if a run shows it |
| palettes (T614) | `SetupGlobalRGBModification` with speed -1 for each kind of change | the vectors draw speeds 0 to 12 only |
