#version 410 core

in vec3 exPosition;
in vec2 exTexcoord;
in vec3 exNormal;

out vec4 FragmentColor;

uniform vec3 BaseColor;

vec3 normalDependentColor(void) {
    vec3 normal = normalize(exNormal);
    vec3 direction = normalize(vec3(1.0, 0.5, 0.25));
    float normalIntensity = 0.5 + 0.5 * dot(normal, direction);
    float tone = 0.55 + 0.45 * normalIntensity;
    return BaseColor * tone;
}

void main(void)
{
    FragmentColor = vec4(normalDependentColor(), 1.0);
}
