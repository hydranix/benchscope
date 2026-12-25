// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
#version 440

layout(location = 0) in vec4 position;
layout(location = 1) in vec2 texturePosition;
layout(location = 0) out vec2 uv;

layout(std140, binding = 0) uniform Parameters {
    mat4 matrix;
    mat4 colorMatrix;
    mat4 referenceMatrix;
    vec4 detail;
    vec4 peaking;
    vec4 reference;
};

void main()
{
    uv = texturePosition;
    gl_Position = matrix * position;
}
