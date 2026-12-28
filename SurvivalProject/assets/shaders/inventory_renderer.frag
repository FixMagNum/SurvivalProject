#version 330 core

in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2DArray uAtlas;
uniform int uTileId;
uniform bool uUseTexture;
uniform vec4 uColor;

void main() {
  if (uUseTexture)
    FragColor = texture(uAtlas, vec3(TexCoord.xy, float(uTileId)));
  else
    FragColor = uColor;

  FragColor.rgb = pow(FragColor.rgb, vec3(1.0 / 2.2));
}