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

#include <string>
#include <variant>

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

constexpr static float EPSILON_CUSTOM = 0.00001f;

using GlobalSettingValueType = std::variant<
    bool,
    int,
    float,
    uint32_t,
    glm::vec3,
    glm::vec4,
    std::string
>;

enum class GlobalSettingOption : uint32_t
{
    Resources_ForceFail,
    Vsync,
    EditorOverlayFlags,
    EditorOverlayFlags_LightIconSize,
    EditorOverlayFlags_LineThickness,
    ViewMode,
    Skybox_Enabled,
    Skybox_Mode,
    Skybox_Cubemap,
    Skybox_Intensity,
    Skybox_Color,
    Skybox_Rotation,
    EditorSettings_NearPlane,
    EditorSettings_FarPlane,
    PostProcessing_Enabled,
    PostProcess_ColorGrading_Invert,
    PostProcess_ColorGrading_Grayscale,
    PostProcess_ColorGrading_Brightness,
    PostProcess_ColorGrading_Contrast,
    PostProcess_ColorGrading_Hue,
    PostProcess_ColorGrading_Saturation,
    PostProcess_ColorGrading_Temperature,
    PostProcess_ColorGrading_VignetteIntensity,
    PostProcess_ColorGrading_VignetteColor,
    PostProcess_KernelEffect_SharpenIntensity,
    PostProcess_KernelEffect_SobelIntensity,
    PostProcess_KernelEffect_EmbossIntensity,
    PostProcess_KernelEffect_BoxBlurIntensity,
    PostProcess_KernelEffect_LaplacianIntensity,
    Max
};
