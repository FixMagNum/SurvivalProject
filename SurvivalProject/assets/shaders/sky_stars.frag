#version 330 core

out vec4 FragColor;

in vec2  TexCoord;
in float InstanceAlpha;

uniform sampler2D uSpriteTexture;

void main()
{
    vec4 color = texture(uSpriteTexture, TexCoord);
    color.a *= InstanceAlpha;

    FragColor = color;
}