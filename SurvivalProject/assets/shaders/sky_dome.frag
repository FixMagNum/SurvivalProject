#version 330 core

in float DomeHeight;

out vec4 FragColor;

uniform vec3 uHorizonColor;
uniform vec3 uZenithColor;

void main()
{
    float t = smoothstep(0.0, 1.0, DomeHeight);

    vec3 skyColor = mix(uHorizonColor, uZenithColor, t);

    FragColor = vec4(skyColor, 1.0);
}