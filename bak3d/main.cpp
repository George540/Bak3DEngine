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

#include "Core/engine.h"
#include "Core/command_line.h"

#include "RHI/Sandbox/rhi_sandbox.h"

/*
 * This is the 'main' function. Program execution begins and ends there.
 *
 * Date created: 09/08/2022.
 *
 * All dependencies and libraries used listed on README.md and root CMakeLists.txt
 */
int main(int argc, char** argv)
{
    CommandLine::initialize(argc, argv);

    int result = 0;
    if (CommandLine::has_flag("-rhi"))
    {
        result = run_rhi_sandbox();
    }
    else
    {
        Bak3DEngine::Initialize();

        Bak3DEngine::Update();

        Bak3DEngine::Shutdown();
    }

    return result;
}
