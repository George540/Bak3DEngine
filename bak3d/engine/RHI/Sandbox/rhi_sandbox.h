#pragma once
#include <memory>

#include "RHI/Backends/opengl_backend.h"
#include "RHI/Caches/descriptor_cache.h"
#include "RHI/Caches/pipeline_cache.h"
#include "RHI/Commands/command_list.h"
#include "RHI/Presentation/swapchain.h"

using namespace RHI;

/**
 * Simple exposed RHI sandbox system for running the RHI standalone.
 * Used for quick testing and reproducing different RHI-specific bugs and exceptions in a simple environment.
 */
class RHISandbox
{
public:
    bool initialize();
    void shutdown();

    void update();
    void render();

private:
    void create_resources();
    void destroy_resources();

    OpenGLBackend m_backend;

    std::unique_ptr<RHISwapchain> m_swapchain;

    RHIPipelineCache m_pipeline_cache;
    RHIDescriptorCache m_descriptor_cache;
    
    RHICommandList m_commands;
};
