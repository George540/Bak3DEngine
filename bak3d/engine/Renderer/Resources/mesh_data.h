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

#include "Common/resource_data.h"

#include "Core/global_definitions.h"

#include "Renderer/bounding_volume.h"
#include "Renderer/renderer_resource.h"
#include "Renderer/Buffers/buffer.h"
#include "Renderer/Buffers/vertex_array.h"

/**
 * GPU-bounded mesh data for the Renderer.
 * Contains buffer objects and GPU draw commands.
 */
class PrimitiveData : public RenderResource
{
public:
    void draw() const;
    void draw_instanced(GLsizei n) const;
    const VertexArray* get_vao() const { return m_vao.get(); }
    const VertexBuffer* get_vbo() const { return m_vbo.get(); }
    const ElementBuffer* get_ebo() const { return m_ebo.get(); }
    GLsizei get_index_count() const { return m_index_count; }
    virtual void bind_vertex_attributes() const {}

protected:
    explicit PrimitiveData(std::string name, uint32_t source_id = 0)
        : RenderResource(std::move(name), source_id), m_vao(std::make_unique<VertexArray>())
    {
        m_vao->bind();
    }
    std::unique_ptr<VertexArray> m_vao;
    std::unique_ptr<VertexBuffer> m_vbo;
    std::unique_ptr<ElementBuffer> m_ebo;
    GLsizei m_index_count = 0;
    GLenum m_draw_mode = GL_TRIANGLES;
};

class MeshData : public PrimitiveData
{
public:
    explicit MeshData(const MeshDescriptor& mesh_descriptor);
    void bind_vertex_attributes() const override;
    const BoundingAABB& get_aabb() const { return m_aabb; }
    const BoundingSphere& get_sphere() const { return m_sphere; }

private:
    BoundingAABB m_aabb;
    BoundingSphere m_sphere;
};

class QuadData : public PrimitiveData
{
public:
    QuadData();
    ~QuadData() override = default;

    void bind_vertex_attributes() const override;
};

class LineData : public PrimitiveData
{
public:
    LineData(const std::vector<glm::vec3>& vertices, const std::vector<GLuint>& indices, const std::string& name);
    ~LineData() override = default;

    void bind_vertex_attributes() const override;
};

class GridData : public PrimitiveData
{
public:
    GridData();
    GridData(int num_of_elements, float grid_size);
    ~GridData() override = default;

    void bind_vertex_attributes() const override;
private:
    int m_number_of_slices;
    float m_grid_size;
};

class BoundingBoxData : public PrimitiveData
{
public:
    BoundingBoxData();
    ~BoundingBoxData() override = default;

    void bind_vertex_attributes() const override;
};
