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

#include <map>
#include <memory>
#include <string>
#include <unordered_map>

#include "RHI/Resources/pipeline.h"
#include "RHI/Resources/shader_module.h"

namespace RHI
{
    /**
     * Avoid re-creating new pipelines for every object. Re-use duplicated pipelines and store a new one.
     */
    class RHIPipelineCache
    {
    public:
        std::shared_ptr<RHIShaderModule> get_shader(RHIShaderStage stage, const std::string& source, const std::string& name = {});
        std::shared_ptr<RHIPipeline> get_pipeline(const RHIPipelineDescriptor& descriptor);
        void clear();

    private:
        struct PipelineHash // Store pipelines using a hash
        {
            std::size_t operator()(const RHIPipelineDescriptor& descriptor) const;
        };
        std::map<std::pair<RHIShaderStage, std::string>, std::shared_ptr<RHIShaderModule>> m_shaders;
        std::unordered_map<RHIPipelineDescriptor, std::shared_ptr<RHIPipeline>, PipelineHash> m_pipelines;
    };
}
