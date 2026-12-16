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

#include "shader_asset.h"
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include "Common/logger.h"

using namespace std;

namespace
{
    string resolve_includes(const string& source, const string& shader_dir)
    {
        string result;
        istringstream stream(source);
        string line;

        static const regex include_pattern(R"re(^\s*#include\s+"([^"]+)"\s*$)re");

        while (getline(stream, line))
        {
            // Strip carriage return for Windows line endings
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }

            if (smatch match; regex_match(line, match, include_pattern))
            {
                // Go one directory up from shader_dir
                auto parent_dir = shader_dir.substr(0, shader_dir.find_last_of("/\\"));
                string include_path = parent_dir + "/" + match[1].str();

                ifstream include_file(include_path);

                if (!include_file.is_open())
                {
                    B3D_LOG_ERROR("Could not open included shader file: %s", include_path.c_str());
                    result += line + "\n"; // leave line in place so the GLSL error is traceable
                    continue;
                }

                stringstream include_stream;
                include_stream << include_file.rdbuf();
                result += include_stream.str() + "\n";
            }
            else
            {
                result += line + "\n";
            }
        }

        return result;
    }

    // Read a single source file, resolve #include directives, return the final string
    string read_source(const string& path)
    {
        const ifstream file(path);
        if (!file.is_open())
        {
            B3D_LOG_ERROR("Shader file not found: %s", path.c_str());
            return {};
        }
        ostringstream stream_buffer;
        stream_buffer << file.rdbuf();
        const string shader_dir = filesystem::path(path).parent_path().string();

        return resolve_includes(stream_buffer.str(), shader_dir);
    }

    const string& primary_path(const ShaderStagePaths& p)
    {
        for (const ShaderStage s : { ShaderStage::Vertex, ShaderStage::Compute, ShaderStage::Fragment, ShaderStage::Geometry })
        {
            if (const auto it = p.find(s); it != p.end())
            {
                return it->second;
            }
        }
        return p.begin()->second;
    }
}

ShaderAsset::ShaderAsset(const ShaderStagePaths& paths, const string& name) : Asset(primary_path(paths), name)
{
    for (const auto& [stage, path] : paths)
    {
        m_stages[stage] = { .path = path, .source = read_source(path) };
    }
}

bool ShaderAsset::is_valid() const
{
    return !m_stages.empty() && ranges::none_of(m_stages, [](const auto& s) { return s.second.source.empty(); });
}
