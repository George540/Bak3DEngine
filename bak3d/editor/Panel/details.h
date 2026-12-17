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

#include "editor_panel.h"

#include "Scene/Objects/camera.h"
#include "Scene/Objects/light.h"
#include "Scene/Objects/Particle/particle_emitter.h"
#include "Scene/Objects/Particle/particle_system.h"

/*
 *  Panel view for object properties.
 */
class Details : public EditorPanel
{
public:
    Details();

    void begin_frame() override;
    void update() override;
    void end_frame() override;
private:
    void draw_object();
    void draw_scene_object_section(SceneObject* selected_object);
    void draw_renderable_object_section(RenderableObject* selected_renderable);
    void draw_camera_section(Camera* camera);
    void draw_light_section(Light* light);
    void draw_model_section();
    void draw_particle_system_section(ParticleSystem* particle_system);
    void draw_particle_emitter_section(ParticleEmitter& emitter);
    void draw_material_section(const std::string& material_key); 
};
