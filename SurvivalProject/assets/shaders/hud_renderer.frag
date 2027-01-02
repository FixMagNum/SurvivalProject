#version 330 core

out vec4 FragColor;

in vec2 TexCoord;
in vec2 LocalUV;

uniform sampler2D uTexture;
uniform float uAlpha;
uniform vec3 uColor;
uniform vec3 uEmptyColor;
uniform float uFillRatio;

void main()
{
	vec4 color = texture(uTexture, TexCoord);

	float isRightSide = step(uFillRatio, LocalUV.x);
	vec3 finalTint = mix(uColor, uEmptyColor, isRightSide);

	vec3 tinted = color.rgb * finalTint;
	FragColor = vec4(pow(tinted, vec3(1.0 / 2.2)), color.a * uAlpha);
}