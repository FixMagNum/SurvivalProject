#version 330 core
layout (location = 0) in uvec2 aData; // data0, data1

out vec2  TexCoord;
out vec2  TileOffset;
flat out uint TileLayer;
out float AO;
out vec3  Normal;
out vec3  FragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

const vec3 normals[6] = vec3[6](
    vec3( 0, 1, 0),
    vec3( 0,-1, 0),
    vec3( 1, 0, 0),
    vec3(-1, 0, 0),
    vec3( 0, 0, 1),
    vec3( 0, 0,-1)
);

// UV углы quad: corner 0..3
// corners дают (0,0)..(1,1) — умножаем на реальный размер quad
const vec2 corners[4] = vec2[4](
    vec2(0,0), vec2(1,0), vec2(1,1), vec2(0,1)
);

const float TILE_SIZE = 1.0 / 16.0;

void main()
{
    uint d0 = aData.x;
    uint d1 = aData.y;

    float px = float((d0 >> 24) & 0xFFu);
    float py = float((d0 >> 16) & 0xFFu);
    float pz = float((d0 >>  8) & 0xFFu);

    uint faceId = (d0 >> 5) & 7u;
    uint ao     = (d0 >> 3) & 3u;
    uint corner = (d0 >> 1) & 3u;

    uint nudge  = d0 & 1u;

    vec3 pos = vec3(px, py, pz);

    // Если nudge — чуть сдвигаем грань воды внутрь (избегаем z-fighting с листвой/стеклом)
    if (nudge != 0u)
        pos -= normals[faceId] * 0.001;

    uint tileId = d1 & 0xFFu;
    TileLayer = tileId;
    uint sizeU  = (d1 >> 8)  & 0xFFu;
    uint sizeV  = (d1 >> 16) & 0xFFu;

    gl_Position = projection * view * model * vec4(pos, 1.0);
    FragPos     = (model * vec4(pos, 1.0)).xyz;

    Normal    = normals[faceId];
    AO        = float(ao) / 3.0;
    TexCoord  = corners[corner] * vec2(float(sizeU), float(sizeV));

    uint tileX = tileId % 16u;
    uint tileY = tileId / 16u;
    TileOffset = vec2(float(tileX), float(tileY)) * TILE_SIZE;
}