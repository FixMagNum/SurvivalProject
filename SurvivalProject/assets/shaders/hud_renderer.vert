#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;
out vec2 LocalUV;

uniform vec2 uScreenSize;
uniform vec2 uSize;
uniform vec4 uUV;
uniform vec2 uPosition;

void main()
{
	vec2 pixelPosition = aPosition.xy * uSize + uPosition;
	vec2 screenPosition = pixelPosition + uScreenSize * 0.5;
	screenPosition = floor(screenPosition + 0.5);
	vec2 ndcPosition = (screenPosition / uScreenSize) * 2.0 - 1.0;

	gl_Position = vec4(ndcPosition, 0.0, 1.0);
	TexCoord = uUV.xy + aTexCoord * uUV.zw;
	LocalUV = aTexCoord;
}