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

#include "renderable_object.h"
#include "Renderer/Buffers/command_buffer.h"
#include "Renderer/Buffers/data_buffer.h"

/*
 * A more advanced particle system
 */
class AdvancedParticleSystem : public RenderableObject, ISimulatable
{
public:
    explicit AdvancedParticleSystem(glm::vec3 position = glm::vec3(0.0f), const std::string& name = "AdvancedParticleSystem");
    ~AdvancedParticleSystem() override = default;

    void update(float dt) override;
    void draw() const override;

    int get_particles_amount() const; // @TODO: Properly set up advanced particle stats and properties

private:
    void emit() const override;
    void simulate() const override;

    std::unique_ptr<VertexArray> m_vao;

    ShaderAssetRef m_emit_compute_shader = nullptr;
    ShaderAssetRef m_simulate_compute_shader = nullptr;

    std::unique_ptr<ShaderStorageBuffer> m_positions_ssbo;

    std::unique_ptr<IndirectCommandBuffer> m_draw_indirect_command_buffer;
    std::unique_ptr<IndirectCommandBuffer> m_dispatch_emit_indirect_command_buffer;
};
