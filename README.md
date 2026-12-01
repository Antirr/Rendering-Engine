# Rendering Engine (C++ · OpenGL · Flecs ECS)

A course project from the Rendering Engines module at Saxion University of Applied Sciences (2026), built to learn how a rendering engine works from the ground up. It's an OpenGL renderer with an engine and editor built on the Flecs ECS. **Still in progress.**

> Most of the work is on the [`ecs`](https://github.com/Antirr/Rendering-Engine/tree/ecs) branch. `main` only has the early renderer.

## What's in it
- **Renderer**: shaders, materials, meshes and models loaded with Assimp, textures with albedo, specular and normal maps, 2D sprites and 3D models.
- **Lighting**: directional, point and spot lights (up to 16, in a uniform buffer), with attenuation, specular strength and an ambient light.
- **ECS architecture**: the engine is split into Flecs modules (window, transform, render, lighting, ImGui, editor). Custom pipeline phases separate rendering from editor UI, and local and world transforms are kept apart.
- **Editor** (Dear ImGui, docking):
  - scene view rendered to a render target
  - hierarchy with a context menu and F2 rename
  - inspector whose fields are drawn from Flecs reflection, so a component only needs its members registered to appear
  - add-component menu, component serialization and a wireframe toggle
  - editor camera that moves while the right mouse button is held

## Tech
C++20 · OpenGL (glad, GLFW) · GLM · Assimp · stb · Flecs · Dear ImGui (docking branch) · CMake

## Building
CMake 3.29+. Dependencies are found with `find_package`, so they need to be installed first, e.g. with vcpkg. Dear ImGui is included under `src/external`.
