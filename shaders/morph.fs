#version 330 core

in vec3 surfacePosition;
in vec3 surfaceNormal;

uniform vec3 eye;
uniform vec3 spotDirection;
uniform float directionalIntensity;
uniform float spotIntensity;
uniform float outerCone;
uniform float innerCone;

uniform mat3 viewNormalMatrix;
uniform vec3 material;

layout(location = 0) out vec4 color;
layout(location = 1) out vec4 viewNormal;

vec3 phong(vec3 normal, vec3 light, vec3 view)
{
    float diffuse = max(dot(normal, light), 0.0);
    float specular = 0.0;
    if (diffuse > 0.0)
        specular = pow(max(dot(reflect(-light, normal), view), 0.0), 32.0);
    return material * diffuse + vec3(0.35 * specular);
}

void main()
{
    vec3 normal = normalize(surfaceNormal);
    vec3 toEye = eye - surfacePosition;
    float distanceSquared = dot(toEye, toEye);
    vec3 view = normalize(toEye);

    vec3 directional = normalize(vec3(-0.55, 0.85, 0.60));
    float cone = smoothstep(outerCone, innerCone, dot(spotDirection, -view));
    vec3 result = material * 0.14;
    result += directionalIntensity * phong(normal, directional, view);
    result += spotIntensity * cone * phong(normal, view, view) / (1.0 + 0.05 * distanceSquared);
    color = vec4(result, 1.0);
    viewNormal = vec4(normalize(viewNormalMatrix * normal), 1.0);
}
