// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Hydranix
#version 440

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 color;

layout(std140, binding = 0) uniform Parameters {
    mat4 matrix;
    mat4 colorMatrix;     // YUV to adjusted RGB
    mat4 referenceMatrix; // picture to reference coordinates
    vec4 detail;          // pixel width, pixel height, sharpening, opacity
    vec4 peaking;         // highlight color, sensitivity (0 = off)
    vec4 reference;       // mode, amount
};

layout(binding = 1) uniform sampler2D planeY;
layout(binding = 2) uniform sampler2D planeU;
layout(binding = 3) uniform sampler2D planeV;
layout(binding = 4) uniform sampler2D toneTable;
layout(binding = 5) uniform sampler2D referenceImage;

const float kBlend = 1.0;
const float kDifference = 2.0;
const float kSplit = 3.0;

float tone(float value, int channel)
{
    // Address the centers of the first and last entry.
    return texture(toneTable, vec2(value * 255.0 / 256.0 + 0.5 / 256.0, 0.5))[channel];
}

void main()
{
    float y = texture(planeY, uv).r;
    float u = texture(planeU, uv).r;
    float v = texture(planeV, uv).r;

    float edge = 0.0;
    if (detail.z > 0.0 || peaking.a > 0.0) {
        vec2 d = detail.xy;
        float n = texture(planeY, uv + vec2(0.0, -d.y)).r;
        float s = texture(planeY, uv + vec2(0.0, d.y)).r;
        float w = texture(planeY, uv + vec2(-d.x, 0.0)).r;
        float e = texture(planeY, uv + vec2(d.x, 0.0)).r;
        float nw = texture(planeY, uv - d).r;
        float se = texture(planeY, uv + d).r;
        float ne = texture(planeY, uv + vec2(d.x, -d.y)).r;
        float sw = texture(planeY, uv + vec2(-d.x, d.y)).r;
        float mean = (n + s + w + e + nw + ne + sw + se) / 8.0;
        vec2 gradient = vec2(ne + 2.0 * e + se - nw - 2.0 * w - sw, sw + 2.0 * s + se - nw - 2.0 * n - ne);
        edge = length(gradient);
        y += detail.z * (y - mean);
    }

    vec3 rgb = clamp((colorMatrix * vec4(y, u, v, 1.0)).rgb, 0.0, 1.0);
    rgb = vec3(tone(rgb.r, 0), tone(rgb.g, 1), tone(rgb.b, 2));

    if (reference.x > 0.0) {
        vec2 position = (referenceMatrix * vec4(uv, 0.0, 1.0)).xy;
        bool inside = all(greaterThanEqual(position, vec2(0.0))) && all(lessThanEqual(position, vec2(1.0)));
        vec4 other = inside ? texture(referenceImage, position) : vec4(0.0);
        if (reference.x == kBlend) {
            rgb = mix(rgb, other.rgb, reference.y * other.a);
        } else if (reference.x == kDifference) {
            rgb = mix(rgb * 0.25, min(abs(rgb - other.rgb) * (1.0 + 4.0 * reference.y), vec3(1.0)), other.a);
        } else if (reference.x == kSplit && uv.x < reference.y) {
            rgb = mix(rgb, other.rgb, other.a);
        }
    }

    if (peaking.a > 0.0) {
        float threshold = mix(1.6, 0.12, peaking.a);
        rgb = mix(rgb, peaking.rgb, smoothstep(threshold, threshold * 1.35, edge));
    }
    color = vec4(rgb, 1.0) * detail.w;
}
