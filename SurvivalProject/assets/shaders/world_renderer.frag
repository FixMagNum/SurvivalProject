#version 330 core

out vec4 FragColor;

flat in uint TileLayer;
in float AO;
in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2DArray textureArray;
uniform bool uUnderwater;
uniform bool uAnimateWater;
uniform bool uAlphaClip;
uniform bool uUseFog;
uniform float uAmbient;
uniform float uTime;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uAppearFade;
uniform vec2 uWaterBaseTile;
uniform vec3 uLightTint;
uniform vec3 uCameraPos;
uniform vec3 uSkyHorizonColor;
uniform vec3 uSkyZenithColor;
uniform vec3 uFogColor;

float getStaticFaceLight(vec3 n)
{
  if (n.y > 0.5)
    return 1.0;
  
  if (n.y < -0.5)
    return 0.1;

  if (abs(n.x) > 0.5)
    return 0.45;
  return 0.20;
}

vec4 sampleAnimatedWater()
{
  float vScroll = 0.0;

  if (uAnimateWater && abs(Normal.y) < 0.5)
    vScroll = fract(uTime * 1.5);

  vec2 normalizedUV = fract(TexCoord + vec2(0.0, vScroll));
  vec2 localUV = normalizedUV;

  if (!uAnimateWater)
    return texture(textureArray, vec3(localUV, float(TileLayer)));

  float animation = uTime;
  int frame0 = int(floor(animation)) % 9;
  int frame1 = (frame0 + 1) % 9;

  float t = smoothstep(0.0, 1.0, fract(animation));

  vec2 f0 = vec2(float(frame0 % 3), float(frame0 / 3));
  vec2 f1 = vec2(float(frame1 % 3), float(frame1 / 3));

  vec2 tile0 = uWaterBaseTile + f0;
  vec2 tile1 = uWaterBaseTile + f1;

  int layer0 = int(tile0.y) * 16 + int(tile0.x);
  int layer1 = int(tile1.y) * 16 + int(tile1.x);

  vec4 c0 = texture(textureArray, vec3(localUV, float(layer0)));
  vec4 c1 = texture(textureArray, vec3(localUV, float(layer1)));

  return mix(c0, c1, t);
}

void main()
{
  vec4 texColor = sampleAnimatedWater();

  if (uAlphaClip && texColor.a < 0.5)
    discard;

  vec3 viewDir = normalize(FragPos - uCameraPos);

  float skyT = smoothstep(0.0, 1.0, viewDir.y);

  vec3 skyColor = mix(uSkyHorizonColor, uSkyZenithColor, skyT);

  float distanceToCamera = length(FragPos - uCameraPos);

  float fogFactor = 0.0;

  if (uUseFog)
    fogFactor = smoothstep(uFogStart, uFogEnd, distanceToCamera);

  float appearFade = clamp(uAppearFade, 0.0, 1.0);

  float skyBlend = 1.0 - appearFade * (1.0 - fogFactor);

  // Static face lighting + AO
  float faceLight = getStaticFaceLight(Normal);

  float light = uAmbient * faceLight;
  light *= mix(0.15, 1.0, AO);

  vec3 rgb = texColor.rgb * light * uLightTint;

  // Block gamma correction
  rgb = pow(max(rgb, vec3(0.0)), vec3(1.0 / 2.2));

  // Background color for distance fade
  vec3 backgroundColor = skyColor;

  if (uUnderwater) {
    backgroundColor = uFogColor;
  }

  // Single blend: chunk fade-in + distance fog
  rgb = mix(rgb, backgroundColor, skyBlend);

  FragColor = vec4(rgb, texColor.a);
}