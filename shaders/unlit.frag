#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform bool hasTexture;
uniform vec3 objectColor;

void main()
{
    vec3 color = hasTexture ? texture(texture_diffuse1, TexCoords).rgb : objectColor;
    FragColor = vec4(color, 1.0);
}