#version 330 core

in vec2 vUV;

out vec4 FragColor;

uniform sampler2D uFontTexture;

void main()
{
    vec4 texColor = texture(uFontTexture, vUV);

    FragColor = texColor;
}