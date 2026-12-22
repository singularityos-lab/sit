#version 450

layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(set = 0, binding = 1) uniform sampler2D group;
layout(std430, set = 0, binding = 2) readonly buffer GradientStops {
    vec4 stops[];
};

layout(push_constant) uniform Pass {
    vec4 p0;
    vec4 p1;
    vec4 p2;
    vec4 p3;
    vec4 p4;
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
    if ((pass.mode & 32) != 0) {
        vec4 sampled = textureLod(group, vec2(here), 0.0);
        int first = pass.size;
        vec4 row0 = stops[2 * first];
        vec4 row1 = stops[2 * first + 2];
        vec4 row2 = stops[2 * first + 4];
        vec4 row3 = stops[2 * first + 6];
        vec4 add = stops[2 * first + 8];
        vec4 bytes = floor(sampled * 255.0 + 0.5);
        vec4 pixel = vec4(0.0);
        if (bytes.a > 0.0) {
            float a = bytes.a / 255.0;
            vec4 value = vec4(bytes.rgb / (255.0 * a), a);
            pixel = vec4(dot(row0, value), dot(row1, value), dot(row2, value), dot(row3, value));
        }
        pixel += add;
        float alpha = pixel.w;
        if (alpha <= 0.0) {
            result = vec4(0.0);
            return;
        }
        alpha = min(alpha, 1.0);
        result = vec4(floor(clamp(pixel.rgb, 0.0, 1.0) * alpha * 255.0 + 0.5), floor(alpha * 255.0 + 0.5)) / 255.0;
        return;
    }
    if ((pass.mode & 64) != 0) {
        vec2 here = gl_FragCoord.xy;
        vec2 outputSize = pass.p3.xy;
        vec2 mapCoord = here / max(outputSize, vec2(1.0));
        vec4 mapSample = textureLod(atlas, mapCoord, 0.0);
        vec2 displacement = pass.p0.zw * (mapSample.rg - pass.p1.xy);
        displacement = clamp(displacement, -pass.p0.xy, pass.p0.xy);
        vec2 childCoord = here + pass.p2.xy + displacement;
        vec4 child = vec4(0.0);
        if (childCoord.x >= 0.0 && childCoord.y >= 0.0 && childCoord.x < pass.p2.z && childCoord.y < pass.p2.w) {
            child = textureLod(group, clamp(childCoord, vec2(0.5), pass.p2.zw - 0.5), 0.0);
        }
        result = child;
        return;
    }
    if ((pass.mode & 128) != 0) {
        vec2 here = gl_FragCoord.xy;
        vec2 sourceCoord = here + pass.p0.xy;
        vec4 value = vec4(0.0);
        if (sourceCoord.x >= 0.0 && sourceCoord.y >= 0.0 && sourceCoord.x < pass.p0.z && sourceCoord.y < pass.p0.w) {
            value = textureLod(group, clamp(sourceCoord, vec2(0.5), pass.p0.zw - 0.5), 0.0);
        }
        result = value;
        return;
    }
    if ((pass.mode & 256) != 0) {
        vec2 here = gl_FragCoord.xy;
        vec2 q = here + pass.p0.xy;
        vec2 size = max(pass.p0.zw, vec2(1.0));
        float u = q.x / size.x;
        float tu = mod(u, 2.0);
        if (tu > 1.0) tu = 2.0 - tu;
        float v = q.y / size.y;
        float tv = mod(v, 2.0);
        if (tv > 1.0) tv = 2.0 - tv;
        result = textureLod(group, clamp(vec2(tu * size.x, tv * size.y), vec2(0.5), size - 0.5), 0.0);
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
