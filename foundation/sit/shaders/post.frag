#version 450

layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(set = 0, binding = 1) uniform sampler2D group;

layout(push_constant) uniform Pass {
    int mode;
    int size;
    int offset;
    int extent;
    int alpha;
} pass;

layout(location = 0) out vec4 result;

uint maskAt(ivec2 at) {
    uint value = uint(textureLod(group, vec2(at) + 0.5, 0.0).a * 255.0 + 0.5);
    if ((pass.mode & 1) != 0) {
        uint product = value * uint(pass.alpha) + 128u;
        value = (product + (product >> 8)) >> 8;
    }
    return value;
}

uvec4 pixelAt(ivec2 at) {
    return uvec4(textureLod(group, vec2(at) + 0.5, 0.0) * 255.0 + 0.5);
}

void blurNode(ivec2 here, bool vertical) {
    int index = vertical ? here.y : here.x;
    uvec4 sum = uvec4(0u);
    for (int k = index - pass.size; k <= index + pass.size; k++) {
        int clamped = clamp(k, 0, pass.extent - 1);
        sum += pixelAt(vertical ? ivec2(here.x, clamped) : ivec2(clamped, here.y));
    }
    uint kernel = uint(2 * pass.size + 1);
    result = vec4(sum / kernel) / 255.0;
}

void main() {
    ivec2 here = ivec2(gl_FragCoord.xy);
    if ((pass.mode & 8) != 0) {
        vec4 source = textureLod(group, vec2(here) + 0.5, 0.0);
        vec4 mask = textureLod(atlas, vec2(here) + 0.5, 0.0);
        float luminance = dot(mask.rgb, vec3(0.2126, 0.7152, 0.0722));
        float factor = mask.a;
        if (pass.size == 1) factor = 1.0 - mask.a;
        if (pass.size == 2) factor = luminance;
        if (pass.size == 3) factor = mask.a - luminance;
        result = source * factor;
        return;
    }
    if ((pass.mode & 16) != 0) {
        result = textureLod(group, vec2(here) + 0.5, 0.0);
        return;
    }
    bool vertical = (pass.mode & 2) != 0;
    if ((pass.mode & 4) != 0) {
        blurNode(here, vertical);
        return;
    }
    int index = (vertical ? here.y : here.x) + pass.offset;
    uint sum = 0u;
    for (int k = index - pass.size + 1; k <= index; k++) {
        if (k >= 0 && k < pass.extent) {
            sum += maskAt(vertical ? ivec2(here.x, k) : ivec2(k, here.y));
        }
    }
    uint size = uint(pass.size);
    float value = float((sum + size / 2u) / size) / 255.0;
    result = vec4(value);
}
