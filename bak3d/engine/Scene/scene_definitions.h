/* ===========================================================================
The MIT License (MIT)

Copyright (c) 2022-2026 George Mavroeidis - GeoGraphics

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
=========================================================================== */

#pragma once

#include <cstdint>

#include "Renderer/renderer_resource.h"

constexpr float DEFAULT_CAMERA_FOV = 30.0f;

enum class SceneObjectType : uint32_t
{
    Camera,
    Debug,
    Light,
    Model,
    Mesh,
    ParticleSystem,
    AdvancedParticleSystem,
    Max
};

// @TODO: Move these completely to the Renderer
/*
 * Additional indirection layer for referencing material, mesh and other resource data on different scene objects.
 */
using MaterialSlot = std::shared_ptr<MaterialRef>;
using MeshSlot = std::shared_ptr<MeshRef>;

// Helper to create a slot preloaded with an asseted slot
inline MaterialSlot make_material_slot(MaterialRef mat)
{
    return std::make_shared<MaterialRef>(std::move(mat));
}

inline MaterialSlot make_material_slot()
{
    return std::make_shared<MaterialRef>(nullptr);
}

inline MeshSlot make_mesh_slot(MeshRef mesh)
{
    return std::make_shared<MeshRef>(std::move(mesh));
}

inline MeshSlot make_mesh_slot()
{
    return std::make_shared<MeshRef>(nullptr);
}
