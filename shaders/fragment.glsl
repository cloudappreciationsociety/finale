#version 330

uniform sampler2D texture0;
uniform vec4 colDiffuse; // From raylib

in vec2 fragTexCoord;
in vec2 fragPosition;
in vec4 fragColor;

out vec4 finalColor;

void main()
{
    vec4 baseColor = texture(texture0, fragTexCoord);
    finalColor = baseColor * colDiffuse * fragColor;
}