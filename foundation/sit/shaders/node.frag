#version 450

layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(set = 0, binding = 1) uniform sampler2D group;
layout(std430, set = 0, binding = 2) readonly buffer GradientStops {
    vec4 stops[];
};

layout(location = 0) noperspective in vec2 position;
layout(location = 1) flat in vec4 outline;
layout(location = 2) flat in vec4 cornerWidths;
layout(location = 3) flat in vec4 cornerHeights;
layout(location = 4) flat in vec4 edge;
layout(location = 5) flat in vec4 color;
layout(location = 6) in vec2 uv;
layout(location = 7) flat in vec4 params;
layout(location = 8) flat in vec4 clipRect;
layout(location = 9) flat in vec4 clipWidths;
layout(location = 10) flat in vec4 clipHeights;
layout(location = 11) flat in vec4 placement;
layout(location = 12) flat in vec4 uvRect;
layout(location = 13) flat in vec4 masks;
layout(location = 14) flat in vec4 clipCut;

layout(location = 0) out vec4 result;

const float PI = 3.1415926535897932384626433832795;
const float SQRT1_2 = 0.70710678118654752440084436210484903;
const float GAUSSIAN_SCALE_FACTOR = 3.0 * sqrt(2.0 * PI) / 4.0;

float tableAt(int index) {
    return stops[index >> 2][index & 3];
}

int fixedProduct(int first, int second) {
    int high;
    int low;
    imulExtended(first, second, high, low);
    uint carry;
    uint sum = uaddCarry(uint(low), 0x8000u, carry);
    return ((high + int(carry)) << 16) | int(sum >> 16);
}

vec4 cairoGoodSample(vec2 point) {
    vec2 atlasSize = vec2(textureSize(atlas, 0));
    ivec2 origin = ivec2(round(min(uvRect.xy, uvRect.zw) * atlasSize));
    vec2 texels = round(abs(uvRect.zw - uvRect.xy) * atlasSize);
    ivec2 size = ivec2(texels);
    vec2 pattern = (point - outline.xy) * texels / (outline.zw - outline.xy);
    int base = int(params.y + 0.5) * 8;
    int cwidth = int(tableAt(base));
    int cheight = int(tableAt(base + 1));
    int xbits = int(tableAt(base + 2));
    int ybits = int(tableAt(base + 3));
    int xshift = 16 - xbits;
    int yshift = 16 - ybits;
    int xoff = ((cwidth << 16) - 65536) >> 1;
    int yoff = ((cheight << 16) - 65536) >> 1;
    int x = int(floor(pattern.x * 65536.0 + 0.5));
    int y = int(floor(pattern.y * 65536.0 + 0.5));
    x = ((x >> xshift) << xshift) + ((1 << xshift) >> 1);
    y = ((y >> yshift) << yshift) + ((1 << yshift) >> 1);
    int px = (x & 0xffff) >> xshift;
    int py = (y & 0xffff) >> yshift;
    int x1 = (x - 1 - xoff) >> 16;
    int y1 = (y - 1 - yoff) >> 16;
    int xparams = base + 4 + px * cwidth;
    int yparams = base + 4 + (1 << xbits) * cwidth + py * cheight;
    ivec4 total = ivec4(0);
    for (int i = 0; i < cheight; ++i) {
        int fy = int(tableAt(yparams + i));
        if (fy == 0) {
            continue;
        }
        int ry = clamp(y1 + i, 0, size.y - 1);
        for (int j = 0; j < cwidth; ++j) {
            int fx = int(tableAt(xparams + j));
            if (fx == 0) {
                continue;
            }
            int rx = clamp(x1 + j, 0, size.x - 1);
            ivec4 pixel = ivec4(round(texelFetch(atlas, origin + ivec2(rx, ry), 0) * 255.0));
            total += pixel * fixedProduct(fx, fy);
        }
    }
    total = clamp((total + 0x8000) >> 16, 0, 255);
    return vec4(total) / 255.0;
}

vec2 cairoPatternPoint(vec2 point, out ivec2 origin, out ivec2 size) {
    vec2 atlasSize = vec2(textureSize(atlas, 0));
    origin = ivec2(round(min(uvRect.xy, uvRect.zw) * atlasSize));
    vec2 texels = round(abs(uvRect.zw - uvRect.xy) * atlasSize);
    size = ivec2(texels);
    return (point - outline.xy) * texels / (outline.zw - outline.xy);
}

ivec4 atlasPixel(ivec2 origin, ivec2 size, int x, int y) {
    return ivec4(round(texelFetch(atlas, origin + ivec2(clamp(x, 0, size.x - 1), clamp(y, 0, size.y - 1)), 0) * 255.0));
}

vec4 cairoBilinearSample(vec2 point) {
    ivec2 origin;
    ivec2 size;
    vec2 pattern = cairoPatternPoint(point, origin, size);
    int x = int(floor(pattern.x * 65536.0 + 0.5)) - 32768;
    int y = int(floor(pattern.y * 65536.0 + 0.5)) - 32768;
    int distx = ((x >> 9) & 127) << 1;
    int disty = ((y >> 9) & 127) << 1;
    int x1 = x >> 16;
    int y1 = y >> 16;
    ivec4 sum = atlasPixel(origin, size, x1, y1) * ((256 - distx) * (256 - disty))
        + atlasPixel(origin, size, x1 + 1, y1) * (distx * (256 - disty))
        + atlasPixel(origin, size, x1, y1 + 1) * ((256 - distx) * disty)
        + atlasPixel(origin, size, x1 + 1, y1 + 1) * (distx * disty);
    return vec4(sum >> 16) / 255.0;
}

vec4 cairoNearestSample(vec2 point) {
    ivec2 origin;
    ivec2 size;
    vec2 pattern = cairoPatternPoint(point, origin, size);
    int x = int(floor(pattern.x * 65536.0 + 0.5));
    int y = int(floor(pattern.y * 65536.0 + 0.5));
    return vec4(atlasPixel(origin, size, (x - 1) >> 16, (y - 1) >> 16)) / 255.0;
}

struct RoundedRect {
    vec4 bounds;
    vec4 widths;
    vec4 heights;
};

float ellipseDistance(vec2 center, vec2 e, vec2 p) {
    p = p - center;
    if (e.x == e.y) {
        return length(p) - e.x;
    }
    vec2 pAbs = abs(p);
    vec2 ei = 1.0 / e;
    vec2 e2 = e * e;
    vec2 ve = ei * vec2(e2.x - e2.y, e2.y - e2.x);
    vec2 t = vec2(0.70710678118654752, 0.70710678118654752);
    for (int i = 0; i < 3; i++) {
        vec2 v = ve * t * t * t;
        vec2 u = normalize(pAbs - v) * length(t * e - v);
        vec2 w = ei * (v + u);
        t = normalize(clamp(w, 0.0, 1.0));
    }
    vec2 nearestAbs = t * e;
    float dist = length(pAbs - nearestAbs);
    return dot(pAbs, pAbs) < dot(nearestAbs, nearestAbs) ? -dist : dist;
}

float rectDistance(vec4 r, vec2 p) {
    vec4 distance = (r - p.xyxy) * vec4(1.0, 1.0, -1.0, -1.0);
    vec2 max2 = max(distance.xy, distance.zw);
    return length(max(max2, 0.0)) + min(max(max2.x, max2.y), 0.0);
}

vec2 cornerOf(RoundedRect r, int corner) {
    return vec2(r.widths[corner], r.heights[corner]);
}

float roundedRectDistance(RoundedRect r, vec2 p) {
    float boundsDistance = rectDistance(r.bounds, p);
    vec2 tl = r.bounds.xy + vec2(1.0, 1.0) * cornerOf(r, 0);
    vec2 tr = r.bounds.zy + vec2(-1.0, 1.0) * cornerOf(r, 1);
    vec2 br = r.bounds.zw + vec2(-1.0, -1.0) * cornerOf(r, 2);
    vec2 bl = r.bounds.xw + vec2(1.0, -1.0) * cornerOf(r, 3);
    vec4 distances = vec4(ellipseDistance(tl, cornerOf(r, 0), p),
                          ellipseDistance(tr, cornerOf(r, 1), p),
                          ellipseDistance(br, cornerOf(r, 2), p),
                          ellipseDistance(bl, cornerOf(r, 3), p));
    bvec4 isOut = bvec4(p.x < tl.x && p.y < tl.y,
                        p.x > tr.x && p.y < tr.y,
                        p.x > br.x && p.y > br.y,
                        p.x < bl.x && p.y > bl.y);
    distances = mix(vec4(boundsDistance), distances, isOut);
    vec2 max2 = max(distances.xy, distances.zw);
    return max(max2.x, max2.y);
}

RoundedRect roundedRectShrink(RoundedRect r, vec4 amount) {
    vec2 origin = r.bounds.xy;
    vec2 size = r.bounds.zw - r.bounds.xy;
    vec2 total = amount.wx + amount.yz;
    vec2 collapsed = vec2(lessThan(size - total, vec2(0.0)));
    vec2 ratio = mix(vec2(1.0), size / max(abs(total), vec2(0.000001)) * sign(total), collapsed);
    origin += amount.wx * ratio;
    size = mix(size - total, vec2(0.0), collapsed);
    vec4 widths = r.widths - vec4(greaterThan(r.widths, vec4(0.0))) * amount.wyyw;
    vec4 heights = r.heights - vec4(greaterThan(r.heights, vec4(0.0))) * amount.xxzz;
    vec4 keep = vec4(greaterThan(widths, vec4(0.0))) * vec4(greaterThan(heights, vec4(0.0)));
    widths = min(widths, size.x) * keep;
    heights = min(heights, size.y) * keep;
    return RoundedRect(vec4(origin, origin + size), widths, heights);
}

float roundedRectCoverage(RoundedRect r, vec2 p) {
    vec2 fw = fwidth(p);
    float scale = max(fw.x, fw.y);
    return clamp(0.5 - roundedRectDistance(r, p) / scale, 0.0, 1.0);
}

vec4 cornerBox(RoundedRect r, int corner) {
    vec2 size = cornerOf(r, corner);
    if (size.x <= 0.0 || size.y <= 0.0) {
        return vec4(0.0);
    }
    float left = corner == 1 || corner == 2 ? r.bounds.z - size.x : r.bounds.x;
    float right = corner == 1 || corner == 2 ? r.bounds.z : r.bounds.x + size.x;
    float top = corner >= 2 ? r.bounds.w - size.y : r.bounds.y;
    float bottom = corner >= 2 ? r.bounds.w : r.bounds.y + size.y;
    return vec4(floor(left), floor(top), ceil(right), ceil(bottom));
}

vec4 unionBox(vec4 first, vec4 second) {
    if (first.z <= first.x || first.w <= first.y) {
        return second;
    }
    if (second.z <= second.x || second.w <= second.y) {
        return first;
    }
    return vec4(min(first.xy, second.xy), max(first.zw, second.zw));
}

float maskedCoverageIn(vec4 boxes[4], vec2 slot, vec2 p, float analytic) {
    if (slot.x < 0.0) {
        return analytic;
    }
    float left = max(boxes[0].z - boxes[0].x, boxes[3].z - boxes[3].x);
    float top = max(boxes[0].w - boxes[0].y, boxes[1].w - boxes[1].y);
    vec2 offsets[4] = vec2[4](vec2(0.0), vec2(left, 0.0), vec2(left, top), vec2(0.0, top));
    vec2 pixel = floor(p);
    for (int corner = 0; corner < 4; corner++) {
        vec4 box = boxes[corner];
        if (all(greaterThanEqual(pixel, box.xy)) && all(lessThan(pixel, box.zw))) {
            return texelFetch(atlas, ivec2(slot + offsets[corner] + pixel - box.xy), 0).a;
        }
    }
    return analytic;
}

float maskedCoverage(RoundedRect r, vec2 slot, vec2 p, float analytic) {
    vec4 boxes[4] = vec4[4](cornerBox(r, 0), cornerBox(r, 1), cornerBox(r, 2), cornerBox(r, 3));
    return maskedCoverageIn(boxes, slot, p, analytic);
}

float differenceCoverage(RoundedRect shape, RoundedRect hole, vec2 slot, vec2 p) {
    float analytic = roundedRectCoverage(shape, p) * (1.0 - roundedRectCoverage(hole, p));
    vec4 boxes[4] = vec4[4](unionBox(cornerBox(shape, 0), cornerBox(hole, 0)), unionBox(cornerBox(shape, 1), cornerBox(hole, 1)),
                            unionBox(cornerBox(shape, 2), cornerBox(hole, 2)), unionBox(cornerBox(shape, 3), cornerBox(hole, 3)));
    return maskedCoverageIn(boxes, slot, p, analytic);
}

float shapeCoverage(RoundedRect r, vec2 p) {
    return maskedCoverage(r, masks.xy, p, roundedRectCoverage(r, p));
}

bool nearHorizontalEdge(vec2 origin, vec2 corner, vec2 p) {
    vec2 d = abs(corner - origin);
    vec2 v = abs(p - origin);
    return v.y * d.x < v.x * d.y;
}

int borderSide(RoundedRect r, vec4 widths, vec2 p) {
    vec2 tl = r.bounds.xy + max(vec2(widths.w, widths.x), cornerOf(r, 0));
    if (p.x < tl.x && p.y < tl.y) {
        return nearHorizontalEdge(r.bounds.xy, tl, p) ? 0 : 3;
    }
    vec2 tr = r.bounds.zy + vec2(-1.0, 1.0) * max(vec2(widths.y, widths.x), cornerOf(r, 1));
    if (p.x > tr.x && p.y < tr.y) {
        return nearHorizontalEdge(r.bounds.zy, tr, p) ? 0 : 1;
    }
    vec2 br = r.bounds.zw - max(vec2(widths.y, widths.z), cornerOf(r, 2));
    if (p.x > br.x && p.y > br.y) {
        return nearHorizontalEdge(r.bounds.zw, br, p) ? 2 : 1;
    }
    vec2 bl = r.bounds.xw + vec2(1.0, -1.0) * max(vec2(widths.w, widths.z), cornerOf(r, 3));
    if (p.x < bl.x && p.y > bl.y) {
        return nearHorizontalEdge(r.bounds.xw, bl, p) ? 2 : 3;
    }
    if (p.y < r.bounds.y + widths.x) {
        return 0;
    }
    if (p.x > r.bounds.z - widths.y) {
        return 1;
    }
    if (p.y > r.bounds.w - widths.z) {
        return 2;
    }
    return 3;
}

float edgesCoverage(vec4 edges, vec2 p) {
    vec2 fw = fwidth(p);
    vec4 pixel = vec4(p - 0.5 * fw, p + 0.5 * fw);
    vec4 overlap = vec4(max(edges.xy, pixel.xy), min(edges.zw, pixel.zw));
    vec2 size = max(overlap.zw - overlap.xy, 0.0) / fw;
    return size.x * size.y;
}

float clipCoverage(vec2 p) {
    if (params.w < 0.5) {
        return 1.0;
    }
    if (params.w < 1.5) {
        return edgesCoverage(clipRect, p);
    }
    RoundedRect clip = RoundedRect(clipRect, clipWidths, clipHeights);
    float rounded = maskedCoverage(clip, masks.zw, p, roundedRectCoverage(clip, p));
    return params.w < 2.5 ? rounded : rounded * edgesCoverage(clipCut, p);
}

vec4 premultiply(vec4 value) {
    return vec4(value.rgb * value.a, value.a);
}

vec4 gradientAt(float t) {
    int first = int(params.y + 0.5);
    int count = int(params.z + 0.5);
    if (color.z > 0.5) {
        t = t - floor(t);
    }
    vec4 previous = premultiply(stops[2 * first]);
    float previousOffset = stops[2 * first + 1].x;
    if (t < previousOffset) {
        return previous;
    }
    for (int i = 1; i < count; i++) {
        vec4 next = premultiply(stops[2 * (first + i)]);
        float nextOffset = stops[2 * (first + i) + 1].x;
        if (t < nextOffset) {
            return mix(previous, next, (t - previousOffset) / (nextOffset - previousOffset));
        }
        previous = next;
        previousOffset = nextOffset;
    }
    return previous;
}

float spanCoverage(float local, float size, float width) {
    return clamp((min(local + 0.5 * width, size) - max(local - 0.5 * width, 0.0)) / width, 0.0, 1.0);
}

float tileAxis(inout float local, float period, float size, float width) {
    if (period <= 0.0) {
        return spanCoverage(local, size, width);
    }
    local = mod(local, period) - 0.5 * (period - size);
    return (local >= 0.0 && local < size) ? 1.0 : 0.0;
}

vec4 colorMatrixOf(vec4 sampled) {
    vec4 bytes = floor(sampled * 255.0 + 0.5);
    vec4 pixel = vec4(0.0);
    if (bytes.a > 0.0) {
        float a = bytes.a / 255.0;
        pixel = mat4(outline, cornerWidths, cornerHeights, edge) * vec4(bytes.rgb / (255.0 * a), a);
    }
    pixel += color;
    float alpha = pixel.w;
    if (alpha <= 0.0) {
        return vec4(0.0);
    }
    alpha = min(alpha, 1.0);
    return vec4(floor(clamp(pixel.rgb, 0.0, 1.0) * alpha * 255.0 + 0.5), floor(alpha * 255.0 + 0.5)) / 255.0;
}

void main() {
    RoundedRect shape = RoundedRect(outline, cornerWidths, cornerHeights);
    float kind = params.x;
    vec4 color0 = color;
    float alpha = 1.0;
    if (kind < 0.5) {
        alpha = shapeCoverage(shape, position);
    } else if (kind < 1.5) {
        vec2 texel = 0.5 / vec2(textureSize(atlas, 0));
        alpha = texture(atlas, clamp(uv, min(uvRect.xy, uvRect.zw) + texel, max(uvRect.xy, uvRect.zw) - texel)).a;
        if (params.y > 0.5) {
            vec2 slots = vec2(textureSize(atlas, 0));
            vec2 earlier = floor(uv * slots - round(min(uvRect.xy, uvRect.zw) * slots)) - masks.xy;
            float previous = 0.0;
            if (all(greaterThanEqual(earlier, vec2(0.0))) && all(lessThan(earlier, edge.zw))) {
                previous = texelFetch(atlas, ivec2(edge.xy + earlier), 0).a;
            }
            float drawn = color.a * previous;
            alpha = drawn < 1.0 ? (min(previous + alpha, 1.0) - previous) / (1.0 - drawn) : 0.0;
        }
    } else if (kind < 2.5) {
        if (params.z > 2.5) {
            color0 = cairoNearestSample(position) * color.a;
        } else if (params.z > 1.5) {
            color0 = cairoBilinearSample(position) * color.a;
        } else if (params.z > 0.5) {
            color0 = cairoGoodSample(position) * color.a;
        } else {
            vec2 texel = 0.5 / vec2(textureSize(atlas, 0));
            vec2 padded = clamp(uv, min(uvRect.xy, uvRect.zw) + texel, max(uvRect.xy, uvRect.zw) - texel);
            color0 = texture(atlas, padded) * color.a;
        }
        alpha = shapeCoverage(shape, position);
    } else if (kind < 3.5) {
        RoundedRect inside = roundedRectShrink(shape, edge);
        alpha = maskedCoverage(shape, masks.xy, position, clamp(roundedRectCoverage(shape, position) - roundedRectCoverage(inside, position), 0.0, 1.0));
        if (params.y >= 0.0 && borderSide(shape, edge, position) != int(params.y + 0.5)) {
            alpha = 0.0;
        }
    } else if (kind > 9.5) {
        vec2 local = position - placement.xy;
        vec2 fw = fwidth(position);
        float cover = tileAxis(local.x, placement.z, color.x, fw.x);
        cover *= tileAxis(local.y, placement.w, color.y, fw.y);
        vec2 q = local - edge.xy;
        float angle = atan(q.y, q.x) + 1.5707963267948966 - edge.z;
        float t = angle / 6.283185307179586;
        color0 = gradientAt(t);
        alpha = cover * shapeCoverage(shape, position);
    } else if (kind > 8.5) {
        float mask = params.y > 0.5 ? texture(atlas, uv).a : 1.0;
        float inside = roundedRectCoverage(shape, position);
        alpha = mask * (params.z > 0.5 ? inside : 1.0 - inside);
    } else if (kind > 6.5) {
        vec2 local = position - placement.xy;
        vec2 fw = fwidth(position);
        float cover = tileAxis(local.x, placement.z, color.x, fw.x);
        cover *= tileAxis(local.y, placement.w, color.y, fw.y);
        float t = 0.0;
        if (kind < 7.5) {
            vec2 direction = edge.zw - edge.xy;
            t = dot(local - edge.xy, direction) / dot(direction, direction);
        } else {
            vec2 q = local - edge.xy;
            q.y *= color.w;
            t = (length(q) - edge.z) / (edge.w - edge.z);
        }
        color0 = gradientAt(t);
        alpha = cover * shapeCoverage(shape, position);
    } else if (kind > 5.5) {
        vec2 inside = clamp(uv, min(uvRect.xy, uvRect.zw) + 0.5, max(uvRect.xy, uvRect.zw) - 0.5);
        vec4 sampled = textureLod(group, inside, 0.0);
        if (mod(floor(params.z / 4.0), 2.0) > 0.5) {
            color0 = colorMatrixOf(sampled);
        } else if (mod(floor(params.z / 8.0), 2.0) > 0.5) {
            color0 = color * sampled.a;
        } else {
            color0 = sampled * color.a;
        }
    } else if (kind < 4.5) {
        RoundedRect shadow = roundedRectShrink(shape, -vec4(edge.z));
        shadow.bounds += edge.xyxy;
        alpha = differenceCoverage(shadow, shape, masks.xy, position);
    } else {
        RoundedRect shadow = roundedRectShrink(shape, vec4(edge.z));
        shadow.bounds += edge.xyxy;
        alpha = differenceCoverage(shape, shadow, masks.xy, position);
    }
    result = color0 * alpha * clipCoverage(position);
}
