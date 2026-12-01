#version 330 core

uniform vec2 viewportScale;
uniform vec2 center;
uniform float zoom;
uniform int depth;

in vec2 clipPosition;
out vec4 fragmentColor;

bool isSierpinski(vec2 point)
{
    const float halfSide = 0.41;
    const float halfHeight = halfSide * 0.8660254038;
    float top = (point.y + halfHeight) / (2.0 * halfHeight);
    float right = (1.0 - top + point.x / halfSide) * 0.5;
    vec3 weights = vec3(1.0 - top - right, right, top);

    if (any(lessThan(weights, vec3(0.0))))
        return false;

    for (int level = 0; level < depth; ++level) {
        if (weights.x >= 0.5)
            weights = 2.0 * weights - vec3(1.0, 0.0, 0.0);
        else if (weights.y >= 0.5)
            weights = 2.0 * weights - vec3(0.0, 1.0, 0.0);
        else if (weights.z >= 0.5)
            weights = 2.0 * weights - vec3(0.0, 0.0, 1.0);
        else
            return false;
    }

    return true;
}

void main()
{
    vec2 point = center + (clipPosition * viewportScale) / (2.0 * zoom);
    const vec3 background = vec3(0.045, 0.064, 0.091);
    const vec3 foreground = vec3(0.249, 0.826, 0.740);
    fragmentColor = vec4(isSierpinski(point) ? foreground : background, 1.0);
}
