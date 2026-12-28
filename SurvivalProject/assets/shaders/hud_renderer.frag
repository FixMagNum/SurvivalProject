#version 330 core

out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D uCrosshairTexture;
uniform float uAlpha;

void main()
{
	vec4 color = texture(uCrosshairTexture, TexCoord);

	FragColor = vec4(pow(color.rgb, vec3(1.0 / 2.2)), color.a * uAlpha);
}