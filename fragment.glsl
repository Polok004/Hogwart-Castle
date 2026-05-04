#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec3 GouraudLight;

out vec4 FragColor;

uniform vec3  viewPos;
uniform vec3  objectColor;
uniform vec3  lightDir;
uniform vec3  directionalLightColor;
uniform int   directionalLightEnabled;
uniform int   useTexture;
uniform sampler2D tex0;
uniform vec2  uvScale;
uniform vec2  uvOffset;
uniform int   lightingModel;
uniform int   textureBlendMode;
uniform float time;
uniform int   isWater;
uniform int   isSky;
uniform int   isDay;
uniform float ambientIntensity;
uniform vec3  u_skyColor;
uniform float u_interiorSunDim;
uniform float u_sortingLightDim;
uniform vec3  u_sortingSpotPos;
uniform vec3  u_sortingSpotColor;
uniform int   u_roadOpen;
uniform float u_roadProgress;

#define MAX_POINT_LIGHTS 32

struct PointLight {
    vec3  position;
    vec3  color;
    float constant, linear, quadratic;
    int   enabled;
};
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int pointLightsEnabled;

struct SpotLight {
    vec3  position;
    vec3  direction;
    vec3  color;
    float cutOff, outerCutOff;
    float constant, linear, quadratic;
    int   enabled;
};
uniform SpotLight spotLight;

uniform int   ambientEnabled, diffuseEnabled, specularEnabled;
uniform float emissiveFactor;
uniform int   texAlphaCutout; // 1 = discard low-alpha pixels

// ── Directional (Sun/Moon) ──────────────────────────────────────────────────
vec3 CalculateDirectionalLight(vec3 norm, vec3 viewDir, vec3 baseCol) {
    vec3  ld      = normalize(-lightDir);
    float diff    = max(dot(norm, ld), 0.0);
    vec3  ambient = vec3(ambientIntensity) * baseCol * u_interiorSunDim;
    vec3  diffuse = diff * directionalLightColor * baseCol * u_interiorSunDim;
    vec3  reflectDir = reflect(-ld, norm);
    float spec    = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3  specular = 0.3 * spec * directionalLightColor * u_interiorSunDim;
    return (ambientEnabled  == 1 ? ambient  : vec3(0))
         + (diffuseEnabled  == 1 ? diffuse  : vec3(0))
         + (specularEnabled == 1 ? specular : vec3(0));
}

// ── Point Lights (candles + lampposts) ────────────────────────────────────
vec3 CalculatePointLight(PointLight light, vec3 norm, vec3 viewDir,
                         vec3 fragPos, vec3 baseCol, bool downSpot) {
    vec3  ld        = normalize(light.position - fragPos);
    float intensity = 1.0;
    if (downSpot) {
        // Lamppost cone: only illuminates fragments below the bulb
        float theta   = dot(ld, vec3(0.0, 1.0, 0.0));
        float epsilon = 0.2;
        intensity = clamp((theta - 0.4) / epsilon, 0.0, 1.0);
    }
    float diff    = max(dot(norm, ld), 0.0);
    vec3  ambient = vec3(0.28) * baseCol;
    vec3  diffuse = diff * light.color * baseCol;
    vec3  reflectDir = reflect(-ld, norm);
    float spec    = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3  specular = 0.35 * spec * light.color;
    float dist    = length(light.position - fragPos);
    float att     = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);
    diffuse  *= intensity * att;
    specular *= intensity * att;
    ambient  *= att * 1.2;
    return (ambientEnabled  == 1 ? ambient  : vec3(0))
         + (diffuseEnabled  == 1 ? diffuse  : vec3(0))
         + (specularEnabled == 1 ? specular : vec3(0));
}

// ── Spot Light (wand / Lumos) ──────────────────────────────────────────────
vec3 CalculateSpotLight(SpotLight light, vec3 norm, vec3 viewDir,
                        vec3 fragPos, vec3 baseCol) {
    vec3  ld      = normalize(light.position - fragPos);
    float diff    = max(dot(norm, ld), 0.0);
    vec3  ambient = vec3(0.28) * baseCol;
    vec3  diffuse = diff * light.color * baseCol;
    vec3  reflectDir = reflect(-ld, norm);
    float spec    = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3  specular = 0.35 * spec * light.color;
    float theta   = dot(ld, normalize(-light.direction));
    float eps     = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / eps, 0.0, 1.0);
    float dist    = length(light.position - fragPos);
    float att     = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);
    diffuse  *= intensity * att;
    specular *= intensity * att;
    ambient  *= att * 1.2;
    return (ambientEnabled  == 1 ? ambient  : vec3(0))
         + (diffuseEnabled  == 1 ? diffuse  : vec3(0))
         + (specularEnabled == 1 ? specular : vec3(0));
}

void main() {
    // ── Texture / albedo ────────────────────────────────────────────────────
    vec4 tSample = vec4(1.0);
    vec3 albedo  = objectColor;
    if (useTexture == 1) {
        vec2 finalUV = TexCoords * uvScale + uvOffset;
        tSample = texture(tex0, finalUV);
        if (textureBlendMode == 0) albedo *= tSample.rgb;
        else                       albedo  = tSample.rgb;
    }
    // Transparent-pixel discard (PNG cutout, checkerboard glass)
    if (texAlphaCutout == 1 && useTexture == 1 && tSample.a < 0.42) discard;

    // Pure texture pass-through (mode 2)
    if (useTexture == 1 && textureBlendMode == 2) {
        FragColor = vec4(tSample.rgb, 1.0);
        return;
    }

    // ── Emissive (flames, orbs, candles) ───────────────────────────────────
    if (emissiveFactor > 0.5) {
        FragColor = vec4(albedo * 1.35, 1.0);
        return;
    }

    // ── Gouraud shading fast-path ───────────────────────────────────────────
    if (lightingModel == 1) {
        FragColor = vec4(GouraudLight * albedo + albedo * 0.12, 1.0);
        return;
    }

    // ── Full Phong lighting ─────────────────────────────────────────────────
    vec3 baseCol  = albedo;
    vec3 norm     = normalize(Normal);
    vec3 viewDir  = normalize(viewPos - FragPos);
    vec3 result   = vec3(0.0);

    if (directionalLightEnabled == 1)
        result += CalculateDirectionalLight(norm, viewDir, baseCol);

    if (pointLightsEnabled == 1) {
        for (int i = 0; i < MAX_POINT_LIGHTS; i++) {
            if (pointLights[i].enabled == 1) {
                // Block exterior lamppost lights from bleeding into interiors
                if (u_interiorSunDim < 0.5 && i >= 8) continue;
                result += CalculatePointLight(pointLights[i], norm, viewDir,
                                              FragPos, baseCol, (i >= 8));
            }
        }
    }

    if (spotLight.enabled == 1)
        result += CalculateSpotLight(spotLight, norm, viewDir, FragPos, baseCol) * 1.5;

    // Dynamic ambient floor for general visibility
    result += baseCol * ambientIntensity;

    // ── Black Lake water effect ─────────────────────────────────────────────
    if (isWater == 1) {
        vec2  uv1 = TexCoords * 15.0 + vec2(time * 0.12,  time * 0.08);
        vec2  uv2 = TexCoords * 10.0 - vec2(time * 0.07,  time * 0.14);
        float r1  = sin(uv1.x) * cos(uv1.y);
        float r2  = sin(uv2.x * 1.3) * cos(uv2.y * 0.9);
        float rip = (r1 + r2) * 0.5;
        result    = mix(vec3(0.03, 0.06, 0.12),
                        vec3(0.08, 0.18, 0.30),
                        max(0.0, rip * 0.5 + 0.5));
        // Golden window reflection streaks
        float gold = max(0.0, sin(TexCoords.x * 60.0 + time)
                            * cos(TexCoords.y * 40.0 + time * 0.6));
        result += vec3(0.6, 0.35, 0.05) * gold * 0.12;
        // Specular sparkle
        result += vec3(0.4, 0.5, 0.7) * pow(max(0.0, rip), 4.0) * 0.4;
    }

    // ── Sorting Hat ceremony spotlight & dimming ────────────────────────────
    result *= u_sortingLightDim;
    if (u_sortingSpotColor.r > 0.0 ||
        u_sortingSpotColor.g > 0.0 ||
        u_sortingSpotColor.b > 0.0) {
        vec3  spotDir  = normalize(FragPos - u_sortingSpotPos);
        float spotDist = length(u_sortingSpotPos - FragPos);
        float sf       = smoothstep(0.992, 0.9992,
                             dot(spotDir, vec3(0.0, -1.0, 0.0)));
        float sa       = 1.0 / (1.0 + 0.005 * spotDist + 0.0002 * spotDist * spotDist);
        result += u_sortingSpotColor * sf * sa * 2.8 * (baseCol + vec3(0.05));
    }

    // ── Distance + height fog ───────────────────────────────────────────────
    float dist       = length(viewPos - FragPos);
    float distFog    = exp(-pow(dist * 0.003, 2.0));
    float hFrac      = clamp((FragPos.y + 40.0) / 40.0, 0.0, 1.0);
    float hScale     = mix(0.015, 0.0, hFrac);
    float heightFog  = exp(-pow(dist * hScale, 2.0));

    // Clear fog corridor along the gate road when open
    if (u_roadOpen == 1 && u_roadProgress > 0.0) {
        float roadHW  = 14.0;
        float roadMinZ = 193.0;
        float roadMaxZ = 390.0;
        float xFrac   = clamp(1.0 - abs(FragPos.x) / roadHW, 0.0, 1.0);
        float inZ     = step(roadMinZ, FragPos.z) * step(FragPos.z, roadMaxZ);
        float clearAmt = xFrac * inZ * u_roadProgress * 0.95;
        heightFog     = mix(heightFog, 1.0, clearAmt);
    }

    float totalFog  = clamp(distFog * heightFog, 0.0, 1.0);
    float fogLift   = clamp((FragPos.y + 40.0) / 50.0, 0.0, 1.0);
    vec3  fogColor  = mix(u_skyColor * 0.95, u_skyColor * 0.25, fogLift);
    vec3  finalColor = mix(fogColor, result, totalFog);

    // ── Procedural sky (night starfield + Milky Way + nebula) ──────────────
    if (isSky == 1) {
        if (isDay == 1) {
            vec3 dayBase = mix(u_skyColor, albedo,
                               useTexture == 1 ? 0.55 : 0.0);
            FragColor = vec4(dayBase, 1.0);
            return;
        }
        vec3  dir = normalize(FragPos);
        float h1  = fract(sin(dot(dir.xy, vec2(127.1, 311.7))) * 43758.5453);
        float h2  = fract(sin(dot(dir.yz, vec2(269.5, 183.3))) * 43758.5453);
        float h3  = fract(sin(dot(dir.xz, vec2( 74.5, 453.1))) * 43758.5453);
        float h4  = fract(sin(dot(dir.xy + dir.z, vec2(341.2, 213.7))) * 53741.9823);
        float big   = step(0.994, h1) * (0.7 + 0.3 * sin(time * 2.1 + h1 * 100.0));
        float mid   = step(0.987, h2) * (0.4 + 0.1 * sin(time * 1.5 + h2 *  80.0));
        float small_ = step(0.975, h3) * 0.30;
        float tiny  = step(0.960, h4) * 0.15;
        float allSt = big + mid + small_ + tiny;
        vec3  sCol  = mix(vec3(0.90, 0.95, 1.00), vec3(1.0, 0.82, 0.55), big  * 0.45);
        sCol        = mix(sCol,                   vec3(0.70, 0.85, 1.00), mid  * 0.30);
        finalColor  = vec3(0.04, 0.09, 0.26);
        if (useTexture == 1) finalColor = mix(finalColor, albedo * 0.55, 0.4);
        finalColor += sCol * allSt;
        float galaxy = smoothstep(0.28, 0.0, abs(dir.y - 0.08)) * 0.07;
        finalColor  += vec3(0.28, 0.38, 0.72) * galaxy;
        float nebula = smoothstep(0.82, 1.0,
        fract(sin(dot(dir.xz, vec2(89.5, 127.3))) * 7843.2));
        finalColor  += vec3(0.20, 0.08, 0.35) * nebula * 0.25;
        float horiz  = pow(max(0.0, 1.0 - abs(dir.y) * 2.5), 3.0) * 0.12;
        finalColor  += vec3(0.18, 0.25, 0.55) * horiz;
    }

    float alpha = (isWater == 1) ? 0.88 : 1.0;
    FragColor = vec4(finalColor, alpha);
}