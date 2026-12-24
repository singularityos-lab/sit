#version 450

layout(location = 0) in vec4 bounds;
layout(location = 1) in vec4 outline;
layout(location = 2) in vec4 cornerWidths;
layout(location = 3) in vec4 cornerHeights;
layout(location = 4) in vec4 edge;
layout(location = 5) in vec4 color;
layout(location = 6) in vec4 uv;
layout(location = 7) in vec4 params;
layout(location = 8) in vec4 clipRect;
layout(location = 9) in vec4 clipWidths;
layout(location = 10) in vec4 clipHeights;
layout(location = 11) in vec4 masks;
layout(location = 12) in vec4 clipCut;

layout(push_constant) uniform Viewport {
    vec2 size;
    float scale;
    vec2 offset;
} viewport;

layout(location = 0) noperspective out vec2 position;
layout(location = 1) flat out vec4 outOutline;
layout(location = 2) flat out vec4 outCornerWidths;
layout(location = 3) flat out vec4 outCornerHeights;
layout(location = 4) flat out vec4 outEdge;
layout(location = 5) flat out vec4 outColor;
layout(location = 6) out vec2 outUv;
layout(location = 7) flat out vec4 outParams;
layout(location = 8) flat out vec4 outClipRect;
layout(location = 9) flat out vec4 outClipWidths;
layout(location = 10) flat out vec4 outClipHeights;
layout(location = 11) flat out vec4 outPlacement;
layout(location = 12) flat out vec4 outUvRect;
layout(location = 13) flat out vec4 outMasks;
layout(location = 14) flat out vec4 outClipCut;

void main() {
    vec2 corners[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(1, 0), vec2(1, 1), vec2(0, 1));
    vec2 corner = corners[gl_VertexIndex];
    float s = viewport.scale;
    vec2 low = bounds.xy * s + viewport.offset;
    vec2 high = (bounds.xy + bounds.zw) * s + viewport.offset;
    vec2 pixel = mix(low, high, corner);
    vec2 along = corner;
    bool exact = (params.x > 0.5 && params.x < 1.5) || (params.x > 5.5 && params.x < 6.5);
    if (!exact) {
        pixel = mix(floor(low + 0.001), ceil(high - 0.001), corner);
        along = (pixel - low) / max(high - low, vec2(0.000001));
    }
    bool shadowPart = params.x > 8.5 && params.x < 9.5;
    if (shadowPart) {
        pixel = mix(floor(low + 0.5), floor(high + 0.5), corner);
        along = (pixel - low) / max(high - low, vec2(0.000001));
    }
    float w = 1.0;
    bool projected = params.x > 5.5 && params.x < 6.5 && mod(params.z, 2.0) > 0.5;
    if (projected) {
        int index = corner.y < 0.5 ? int(corner.x) : 3 - int(corner.x);
        pixel = vec2(cornerWidths[index], cornerHeights[index]) * s + viewport.offset;
        along = corner;
        w = edge[index];
    }
    position = pixel;
    outOutline = vec4(outline.xy, outline.xy + outline.zw) * s + viewport.offset.xyxy;
    outCornerWidths = cornerWidths * s;
    outCornerHeights = cornerHeights * s;
    outEdge = params.x > 0.5 && params.x < 1.5 ? edge : edge * s;
    if (params.x > 5.5 && params.x < 6.5 && mod(floor(params.z / 4.0), 2.0) > 0.5) {
        outOutline = outline;
        outCornerWidths = cornerWidths;
        outCornerHeights = cornerHeights;
        outEdge = edge;
    }
    outColor = color;
    if (params.x > 6.5) {
        outColor = vec4(color.xy * s, color.zw);
    }
    outPlacement = vec4(uv.xy * s + viewport.offset, uv.zw * s);
    outUv = mix(uv.xy, uv.zw, along);
    outUvRect = uv;
    outParams = params;
    outClipRect = clipRect * s + viewport.offset.xyxy;
    outClipWidths = clipWidths * s;
    outClipHeights = clipHeights * s;
    outMasks = masks;
    outClipCut = clipCut * s + viewport.offset.xyxy;
    gl_Position = vec4((pixel / viewport.size * 2.0 - 1.0) * w, 0.0, w);
}
