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

#include "command_line.h"

#include <algorithm>
#include <cctype>

using namespace std;

vector<string> CommandLine::s_args;

namespace
{
    string to_lower(string s)
    {
        ranges::transform(s, s.begin(), [](const unsigned char c) { return static_cast<char>(tolower(c)); });
        return s;
    }
}

void CommandLine::initialize(const int argc, char** argv)
{
    s_args.clear();

    for (int i = 1; i < argc; ++i) // skip argv[0] (exe path)
    {
        s_args.push_back(to_lower(argv[i]));
    }
}

bool CommandLine::has_flag(const string_view flag)
{
    const string target = to_lower(string(flag));

    return ranges::any_of(s_args, [&](const string& arg)
    {
        return arg == target || arg.starts_with(target + "=");
    });
}

bool CommandLine::get_value(const string_view key, string& out_value)
{
    const string prefix = to_lower(string(key)) + "=";

    for (const string& arg : s_args)
    {
        if (arg.starts_with(prefix))
        {
            out_value = arg.substr(prefix.size());
            return true;
        }
    }

    return false;
}
