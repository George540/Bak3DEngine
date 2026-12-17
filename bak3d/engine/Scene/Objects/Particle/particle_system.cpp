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

#include "particle_system.h"

#include "Common/logger.h"

#include "Renderer/renderer_resources.h"
#include "Renderer/Resources/mesh_data.h"
#include "Renderer/Resources/shader.h"
#include "Renderer/Resources/texture.h"

using namespace std;

ParticleSystem::ParticleSystem(glm::vec3 position, const string& name)
    : RenderableObject(RenderResources::get_material("particle"), position, name)
{
    object_type = SceneObjectType::ParticleSystem;
    m_mesh_slot = make_mesh_slot(RenderResources::get_mesh("Quad"));

    // Add one emitter by default
    add_emitter();

    B3D_LOG_INFO("Particle System '%s' created.", name.c_str());
}

ParticleSystem::~ParticleSystem()
{
    m_emitters.clear();
    m_emitter_gpu.clear();
}

void ParticleSystem::ensure_ibo_capacity(const ParticleEmitter& emitter)
{
    const string& emitter_name = emitter.get_name();
    const int needed = emitter.get_max_particles();
    auto& gpu_data = m_emitter_gpu[emitter_name];

    if (gpu_data.current_capacity >= needed)
    {
        return;
    }

    const GLsizei byte_size = static_cast<GLsizei>(sizeof(ParticleInstanceData)) * needed;

    // Allocate new IBO
    gpu_data.ibo = make_unique<InstanceBuffer>(byte_size, nullptr, GL_DYNAMIC_DRAW);
    gpu_data.current_capacity = needed;

    gpu_data.vao = make_unique<VertexArray>();
    gpu_data.vao->bind();

    // Attribute 0: quad vertex from the shared VBO
    (*m_mesh_slot)->get_vbo()->bind();
    gpu_data.vao->set_attrib_pointer(0, 4, GL_FLOAT, GL_FALSE, VEC4_SIZE, nullptr);

    // Attributes 1-4: per-instance data from this emitter's IBO
    gpu_data.ibo->bind();
    constexpr GLsizei stride = sizeof(ParticleInstanceData);
    gpu_data.vao->set_attrib_pointer(1, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(ParticleInstanceData, position)), 1);
    gpu_data.vao->set_attrib_pointer(2, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(ParticleInstanceData, color)), 1);
    gpu_data.vao->set_attrib_pointer(3, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(ParticleInstanceData, scale)), 1);
    (*m_mesh_slot)->get_ebo()->bind();
    gpu_data.vao->unbind();
}

bool ParticleSystem::emitter_name_exists(const string& name) const
{
    return ranges::any_of(m_emitters, [&name](const unique_ptr<ParticleEmitter>& e){ return e->get_name() == name; });
}

void ParticleSystem::update(const float dt)
{
    if (!m_is_visible)
    {
        return;
    }

    for (auto& emitter : m_emitters)
    {
        emitter->update(dt, transform.get_local_position());
        ensure_ibo_capacity(*emitter);

        // Upload instance data
        auto& gpu_data = m_emitter_gpu[emitter->get_name()];
        const auto& instance_data = emitter->get_instance_data();

        gpu_data.ibo->bind();
        gpu_data.ibo->bind_buffer_sub_data(
            instance_data.data(),
            sizeof(ParticleInstanceData) * emitter->get_max_particles(),
            0);
        gpu_data.ibo->unbind();
    }

    RenderableObject::update(dt);
}

void ParticleSystem::draw() const
{
    if (!m_is_visible)
    {
        return;
    }

    (*m_material_slot)->set_int("sprite", 0);
    RenderableObject::draw();

    for (const auto& emitter : m_emitters)
    {
        if (!emitter->is_enabled() || emitter->get_alive_count() == 0)
        {
            continue;
        }

        auto it = m_emitter_gpu.find(emitter->get_name());
        if (it == m_emitter_gpu.end() || !it->second.ibo || !it->second.vao)
        {
            continue;
        }

        it->second.vao->bind();

        const TextureRef& texture = emitter->get_texture();
        if (texture)
        {
            texture->bind(0);
        }

        glDrawElementsInstanced(
            GL_TRIANGLES,
            static_cast<GLsizei>(QUAD_INDICES.size()),
            GL_UNSIGNED_INT,
            nullptr,
            emitter->get_max_particles() // GPU clips dead particles via alpha = 0
        );

        emitter->draw();

        if (texture)
        {
            Texture2D::unbind();
        }

        it->second.vao->unbind();
    }

    (*m_material_slot)->get_shader()->unuse();
}

ParticleEmitter* ParticleSystem::add_emitter(const string& name, const ParticleEmitterConfig& emitter_config)
{
    // Guard against duplicate names
    string unique_name = name;
    if (emitter_name_exists(unique_name))
    {
        int suffix = 1;
        do
        {
            unique_name = name + "_" + to_string(suffix);
            ++suffix;
        }
        while (emitter_name_exists(unique_name));

        B3D_LOG_INFO("ParticleSystem: emitter name '%s' already exists, renamed to '%s'.", name.c_str(), unique_name.c_str());
    }

    auto emitter = make_unique<ParticleEmitter>(unique_name, move(emitter_config));
    ParticleEmitter* raw = emitter.get();
    m_emitters.push_back(std::move(emitter));

    m_emitter_gpu[unique_name];
    ensure_ibo_capacity(*raw);

    B3D_LOG_INFO("ParticleSystem: emitter '%s' added (%d max particles).", unique_name.c_str(), emitter_config.max_particles);

    return raw;
}

void ParticleSystem::remove_emitter(const string& name)
{
    const auto it = ranges::find_if(m_emitters, [&name](const unique_ptr<ParticleEmitter>& e){ return e->get_name() == name; });

    if (it == m_emitters.end())
    {
        B3D_LOG_WARNING("ParticleSystem: emitter '%s' not found for removal.", name.c_str());
        return;
    }

    m_emitters.erase(it);
    m_emitter_gpu.erase(name);
    B3D_LOG_INFO("ParticleSystem: emitter '%s' removed.", name.c_str());
}

void ParticleSystem::remove_last_emitter()
{
    if (m_emitters.empty())
    {
        B3D_LOG_WARNING("ParticleSystem: no emitters to remove.");
        return;
    }

    const string name = m_emitters.back()->get_name();
    m_emitters.pop_back();
    m_emitter_gpu.erase(name);

    B3D_LOG_INFO("ParticleSystem: last emitter '%s' removed.", name.c_str());
}

ParticleEmitter* ParticleSystem::get_emitter(const string& name) const
{
    for (const auto& emitter : m_emitters)
    {
        if (emitter->get_name() == name)
        {
            return emitter.get();
        }
    }
    return nullptr;
}
