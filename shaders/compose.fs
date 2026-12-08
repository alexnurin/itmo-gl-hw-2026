#version 330 core

in vec2 uv;
out vec4 color;

uniform sampler2D depthMap;
uniform sampler2D normalMap;
uniform sampler2D occlusionMap;
uniform sampler2D sceneColor;
uniform mat4 inverseProjection;
uniform int blurRadius;
uniform float depthTolerance;
uniform bool showOcclusion;

float viewDepth(float depth)
{
    vec4 position = inverseProjection * vec4(0.0, 0.0, depth * 2.0 - 1.0, 1.0);
    return position.z / position.w;
}

float filteredVisibility(ivec2 pixel, float centerDepth)
{
    if (blurRadius == 0)
        return texelFetch(occlusionMap, pixel, 0).r;

    vec3 normal = normalize(texelFetch(normalMap, pixel, 0).xyz);
    float centerZ = viewDepth(centerDepth);
    float sigma = max(1.0, float(blurRadius) * 0.6);
    ivec2 last = textureSize(occlusionMap, 0) - ivec2(1);
    float sum = 0.0;
    float weights = 0.0;

    for (int y = -blurRadius; y <= blurRadius; ++y) {
        for (int x = -blurRadius; x <= blurRadius; ++x) {
            ivec2 samplePixel = clamp(pixel + ivec2(x, y), ivec2(0), last);
            float depth = texelFetch(depthMap, samplePixel, 0).r;
            if (depth >= 1.0)
                continue;
            float dz = (viewDepth(depth) - centerZ) / depthTolerance;
            vec3 sampleNormal = normalize(texelFetch(normalMap, samplePixel, 0).xyz);
            float normalWeight = pow(max(dot(normal, sampleNormal), 0.0), 8.0);
            float weight = exp(-0.5 * (float(x * x + y * y) / (sigma * sigma) + dz * dz)) * normalWeight;
            sum += weight * texelFetch(occlusionMap, samplePixel, 0).r;
            weights += weight;
        }
    }

    return sum / weights;
}

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    if (showOcclusion) {
        color = vec4(vec3(texelFetch(occlusionMap, pixel, 0).r), 1.0);
        return;
    }

    vec4 scene = texture(sceneColor, uv);
    float depth = texelFetch(depthMap, pixel, 0).r;
    color = depth >= 1.0 ? scene : vec4(scene.rgb * filteredVisibility(pixel, depth), scene.a);
}
