#version 330

uniform sampler2D texture0;
uniform vec4 colDiffuse; // From raylib

// Damage flash
uniform vec2 resolution;
uniform float hit_health_ratio; // Health ratio right after the last hit
uniform float time_since_hit; // Seconds since flash start

in vec2 fragTexCoord;
in vec2 fragPosition;
in vec4 fragColor;

out vec4 finalColor;

const vec3 BLOOD_RED = vec3(0.6, 0.0, 0.0);

// Flashes only happen at or below this health ratio
const float LOW_HEALTH_THRESHOLD = 0.6;

const float MIN_INTENSITY = 0.25;
const float MAX_INTENSITY = 0.9;
const float MIN_DURATION = 0.35;
const float MAX_DURATION = 1.0;

// How far out from the center the red starts (0 = center, 1 = corners)
const float INNER_EDGE = 0.6;

float flash_strength() {
    if (hit_health_ratio > LOW_HEALTH_THRESHOLD) {
        return 0.0;
    }

    // 0 at the threshold, 1 at 0 HP
    float t = 1.0 - (max(hit_health_ratio, 0.0) / LOW_HEALTH_THRESHOLD);

    float strength = mix(MIN_INTENSITY, MAX_INTENSITY, t);
    float duration = mix(MIN_DURATION, MAX_DURATION, t);

    return strength * clamp(1.0 - (time_since_hit / duration), 0.0, 1.0);
}

void main()
{
    vec4 color = texture(texture0, fragTexCoord) * colDiffuse * fragColor;

    float flash = flash_strength();
    if (flash > 0.0) {
        // 0 at the center of the screen, 1 at the corners
        vec2 p = abs(gl_FragCoord.xy / resolution * 2.0 - 1.0);
        float corner = length(p) / sqrt(2.0);

        float mask = smoothstep(INNER_EDGE, 1.0, corner);

        color.rgb = mix(color.rgb, BLOOD_RED, mask * flash);
    }

    finalColor = color;
}