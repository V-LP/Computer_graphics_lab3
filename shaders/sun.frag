#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform bool hasTexture;
uniform vec3 sunColor;
uniform float time;

void main()
{
    vec3 color;
    if (hasTexture) {
        color = texture(texture_diffuse1, TexCoords).rgb;
    } else {
        color = sunColor;
    }
    
    // Add glow effect
    float glow = sin(time * 2.0) * 0.1 + 1.0;
    color *= glow;
    
    FragColor = vec4(color, 1.0);
}
