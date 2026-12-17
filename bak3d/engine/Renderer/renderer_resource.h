#pragma once
#include <string>
#include "Common/shared_ref.h"

// Anything owning GPU objects. Built only from a *Desc by RenderResources.
/**
 * GPU-owned resource version of an entity used by the Renderer.
 */
class RenderResource
{
public:
    virtual ~RenderResource() = default;
    RenderResource(const RenderResource&) = delete;
    RenderResource& operator=(const RenderResource&) = delete;
    const std::string& get_object_name() const { return m_name; }
    uint32_t get_source_id() const { return m_source_id; }

protected:
    RenderResource(std::string name, const uint32_t source_id) : m_name(std::move(name)), m_source_id(source_id) {}

private:
    std::string m_name;
    uint32_t m_source_id;
};

class Shader;
class Texture2D;
class MaterialModule;
class PrimitiveData;

using ShaderRef = SharedResourceRef<Shader>;
using TextureRef = SharedResourceRef<Texture2D>;
using MaterialRef = SharedResourceRef<MaterialModule>;
using MeshRef = SharedResourceRef<PrimitiveData>;
