#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 mvp;
uniform float morph;

out vec3 surfacePosition;
out vec3 surfaceNormal;

void main()
{
    surfacePosition = position;
    surfaceNormal = normal;
    if (morph > 0.0) {
        vec3 sphere = normalize(position);
        surfacePosition = mix(position, sphere, morph);
        surfaceNormal = normalize(mix(normal, sphere, morph));
    }
    gl_Position = mvp * vec4(surfacePosition, 1.0);
}
