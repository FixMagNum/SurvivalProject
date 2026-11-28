#version 330 core

layout (location = 0) in vec3  aPosition;
layout (location = 1) in vec2  aTexCoord;
layout (location = 2) in vec3  aInstancePosition;
layout (location = 3) in float aInstanceSize;
layout (location = 4) in float aInstanceAlpha;

out vec2  TexCoord;
out float InstanceAlpha;

uniform mat4 view;
uniform mat4 projection;

void main()
{
    vec3 cameraRight = vec3(view[0][0], view[1][0], view[2][0]);
    vec3 cameraUp    = vec3(view[0][1], view[1][1], view[2][1]);

    vec3 worldPos =
        aInstancePosition
        + cameraRight * aPosition.x * aInstanceSize
        + cameraUp    * aPosition.y * aInstanceSize;

    gl_Position = projection * view * vec4(worldPos, 1.0);

    TexCoord = aTexCoord;
    InstanceAlpha = aInstanceAlpha;
}