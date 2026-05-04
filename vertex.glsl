#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

uniform mat4 model, view, projection;
uniform vec3 lightDir;
uniform vec3 directionalLightColor;
uniform int directionalLightEnabled;
uniform int lightingModel;
uniform int ambientEnabled, diffuseEnabled;
uniform int isDay;
uniform float ambientIntensity;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec3 GouraudLight;

void main() {
    FragPos    = vec3(model * vec4(aPos, 1.0));
    Normal     = mat3(transpose(inverse(model))) * aNormal;
    TexCoords  = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);

    GouraudLight = vec3(1.0);
    if (lightingModel == 1 && directionalLightEnabled == 1) {
        vec3 n   = normalize(Normal);
        vec3 ld  = normalize(-lightDir);
        float nd = max(dot(n, ld), 0.0);
        vec3 amb = (ambientEnabled == 1) ? vec3(ambientIntensity) * directionalLightColor : vec3(0.0);
        vec3 dif = (diffuseEnabled == 1) ? (nd * directionalLightColor) : vec3(0.0);
        GouraudLight = amb + dif;
    }
}