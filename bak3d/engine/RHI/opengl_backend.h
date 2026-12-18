#pragma once

#include "rhi_backend.h"

class OpenGLBackend final : public RHIBackend
{
public:
    RHIBackendType get_type() const override { return RHIBackendType::OpenGL; }
    bool initialize(GLFWwindow* window) override;
    void shutdown() override;
    const RHICapabilities& get_capabilities() const override { return m_capabilities; }

private:
    RHICapabilities m_capabilities;
};
