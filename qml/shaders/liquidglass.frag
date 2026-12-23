#version 440
// Liquid glass over what lies behind the island (after liquid-glass-react):
// the backdrop is bent towards the inside near the rim, as through a thick
// convex edge, split into its colors there, frosted a little and made more
// vivid, with a thin bright rim that catches the light from the pointer.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 size;          // the item, in pixels
    float radius;       // the island's corner radius
    float bezel;        // how far in from the rim the glass bends, in pixels
    float refraction;   // how far the backdrop shifts at the very rim, in pixels
    float aberration;   // color split at the rim, 0..1
    float frost;        // blur radius, in pixels
    float saturation;   // 1 = as is
    float shine;        // rim highlight strength
    float hung;         // 1: it hangs from the screen's edge; 0: it floats, round on every side
    vec2 light;         // unit vector towards the light, in the item's space
};
layout(binding = 1) uniform sampler2D source;

// Distance to a rounded rectangle centred on 0, half size b: negative inside.
float roundedBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + r;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

// Hung, the island's top edge sits above the screen, like a notch: only the
// bottom corners are round within the item.
float shape(vec2 px) {
    vec2 center = vec2(size.x * 0.5, (size.y - radius * hung) * 0.5);
    vec2 half_ = vec2(size.x * 0.5, (size.y + radius * hung) * 0.5);
    return roundedBox(px - center, half_, radius);
}

// The backdrop around px, frosted: a small spiral of taps.
vec3 frosted(vec2 px) {
    const int TAPS = 12;
    vec3 sum = vec3(0.0);
    vec2 lo = vec2(0.5) / size, hi = vec2(1.0) - lo;
    for (int i = 0; i < TAPS; ++i) {
        float a = float(i) * 2.39996;
        float r = frost * sqrt((float(i) + 0.5) / float(TAPS));
        sum += texture(source, clamp((px + vec2(cos(a), sin(a)) * r) / size, lo, hi)).rgb;
    }
    return sum / float(TAPS);
}

void main() {
    vec2 px = qt_TexCoord0 * size;
    float d = shape(px);
    float inside = -d;                       // distance in from the rim
    float alpha = clamp(inside + 0.5, 0.0, 1.0);
    if (alpha <= 0.0) {
        fragColor = vec4(0.0);
        return;
    }

    // The rim's outward normal.
    vec2 e = vec2(0.75, 0.0);
    vec2 n = vec2(shape(px + e.xy) - shape(px - e.xy), shape(px + e.yx) - shape(px - e.yx));
    n = length(n) > 1e-4 ? normalize(n) : vec2(0.0, 1.0);

    // Bend: strongest at the rim, gone past the bezel.
    float t = clamp(inside / max(bezel, 1.0), 0.0, 1.0);
    float bend = (1.0 - t) * (1.0 - t);
    float shift = refraction * bend;
    vec2 toward = -n;                         // the backdrop is pulled from inside

    vec3 col;
    if (aberration > 0.0 && bend > 0.001) {
        float split = aberration * bend;
        col.r = frosted(px + toward * shift * (1.0 + split)).r;
        col.g = frosted(px + toward * shift).g;
        col.b = frosted(px + toward * shift * (1.0 - split)).b;
    } else {
        col = frosted(px + toward * shift);
    }

    // More vivid, like the glass gathers the light.
    float luma = dot(col, vec3(0.2126, 0.7152, 0.0722));
    col = clamp(mix(vec3(luma), col, saturation), 0.0, 1.0);

    // A thin bright rim, brightest where it faces the light, and a faint
    // glow inside the edge.
    float rim = 1.0 - smoothstep(0.0, 1.8, inside);
    float facing = dot(n, light);
    float spec = rim * (0.22 + 0.78 * pow(max(facing, 0.0), 2.0)) + rim * 0.35 * pow(max(-facing, 0.0), 3.0);
    float glow = pow(1.0 - t, 3.0) * 0.08;
    col = col + vec3(spec * shine + glow);

    float a = alpha * qt_Opacity;
    fragColor = vec4(clamp(col, 0.0, 1.0) * a, a);
}
