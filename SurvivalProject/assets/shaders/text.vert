#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aUV;

uniform vec2 uScreenSize;
uniform vec4 uRect;
uniform vec4 uUVRect;

out vec2 vUV;

void main()
{
    vec2 pixelPos = uRect.xy + aPos.xy * uRect.zw;

    vec2 ndc = pixelPos / (uScreenSize * 0.5);

    gl_Position = vec4(ndc, 0.0, 1.0);

    float u = mix(uUVRect.x, uUVRect.z, aUV.x);
    float v = mix(uUVRect.w, uUVRect.y, aUV.y);
    vUV = vec2(u, v);
}