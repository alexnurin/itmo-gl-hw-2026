#version 330 core

in vec2 uv;
out float visibility;

uniform sampler2D depthMap;
uniform sampler2D normalMap;
uniform mat4 projection;
uniform mat4 inverseProjection;
uniform int sampleCount;

vec3 viewPosition(vec2 coord, float depth)
{
    vec4 point = inverseProjection * vec4(coord * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    return point.xyz / point.w;
}

void main()
{
    float depth = texture(depthMap, uv).r;
    if (depth >= 1.0) {
        visibility = 1.0;
        return;
    }

    vec3 position = viewPosition(uv, depth);
    vec3 normal = normalize(texture(normalMap, uv).xyz);
    vec3 up = abs(normal.z) < 0.99 ? vec3(0, 0, 1) : vec3(0, 1, 0);
    vec3 tangent = normalize(cross(up, normal));
    vec3 bitangent = cross(normal, tangent);
    float rotation = 6.2831853 * fract(sin(dot(gl_FragCoord.xy, vec2(127.1, 311.7))) * 43758.5453);
    const float radius = 0.85;
    float occluded = 0.0;

    for (int i = 0; i < sampleCount; ++i) {
        float height = (float(i) + 0.5) / float(sampleCount);
        float angle = rotation + float(i) * 2.39996323;
        float horizontal = sqrt(1.0 - height * height);
        vec3 direction = normal * height +
                         horizontal * (tangent * cos(angle) + bitangent * sin(angle));
        float distance = radius * mix(0.2, 1.0, fract(float(i) * 0.618034 + 0.37));
        vec3 samplePosition = position + direction * distance;
        vec4 clip = projection * vec4(samplePosition, 1.0);
        if (clip.w <= 0.0 || abs(clip.z) > clip.w)
            continue;

        vec2 coord = clip.xy / clip.w * 0.5 + 0.5;
        if (any(lessThan(coord, vec2(0.0))) || any(greaterThan(coord, vec2(1.0))))
            continue;
        float storedDepth = texture(depthMap, coord).r;
        if (storedDepth >= 1.0)
            continue;

        float storedZ = viewPosition(coord, storedDepth).z;
        if (storedZ > samplePosition.z + 0.025) {
            float separation = abs(position.z - storedZ);
            occluded += 1.0 - smoothstep(radius * 0.5, radius, separation);
        }
    }

    visibility = 1.0 - occluded / float(sampleCount);
}
