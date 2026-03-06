# TempleRise Mobile Action Engine (Starter)

This repository now contains a **starter engine core** for building a mobile action game inspired by cinematic melee combat.

## What exists now

- C++20 project with CMake build (`CMakeLists.txt`)
- GLFW-integrated window + input loop (desktop dev foundation for mobile-targeted systems)
- OpenGL 3.3 render path that opens a 3D scene and draws a rotating cube
- Engine application loop with target FPS pacing
- World container and system update flow
- Combat state machine foundation (light combo, heavy attack, dodge, stun-ready state)
- Runnable simulation entry point (`src/main.cpp`)

## Build and run

```bash
cmake -S . -B build
cmake --build build
./build/temple_rise
```

## Controls

- `Esc`: quit

## Next engine milestones

1. **Platform layer**: Android/iOS input, audio, haptics, lifecycle hooks
2. **Renderer**: Vulkan/Metal abstraction with frame graph and GPU resource manager
3. **Animation system**: blend trees, root motion, combat cancel windows
4. **Physics and collision**: character controller, hitboxes/hurtboxes, ragdoll bridge
5. **Gameplay framework**: abilities, enemy AI behaviors, lock-on camera, boss systems
6. **Tooling**: hot reload, data-driven tuning, performance capture, mobile profiling

## Important scope note

A full "God of War" quality engine is a multi-year effort by large teams. This repo is intentionally bootstrapped as a clean, extensible base so we can build toward that level step by step.
