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

#include <iostream>

#include "axis.h"

#include "Common/logger.h"

#include "Core/global_definitions.h"

#include "Renderer/Resources/mesh_data.h"

Axis::Axis(const MaterialRef& material)
	: RenderableObject(material, glm::vec3(0.0f, 0.0f, 0.0f), "Axis")
{
	m_is_editor_only = true;
	object_type = SceneObjectType::Debug;
	transform.set_local_scale(glm::vec3(3.0f));
	update_self_and_children();

	B3D_LOG_INFO("Setting up 3D axis gizmo...");
}

void Axis::draw() const
{
	RenderableObject::draw();

	(*m_mesh_slot)->get_vao()->unbind();
	glDrawElements(GL_LINES, static_cast<GLsizei>(AXIS_INDICES.size()), GL_UNSIGNED_INT, nullptr);
	(*m_mesh_slot)->get_vao()->unbind();
}
