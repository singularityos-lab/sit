#version 450

layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(set = 0, binding = 1) uniform sampler2D group;
layout(std430, set = 0, binding = 2) readonly buffer GradientStops {
    vec4 stops[];
};

layout(location = 0) in vec2 position;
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

layout(location = 0) out vec4 result;

const float PI = 3.1415926535897932384626433832795;
const float SQRT1_2 = 0.70710678118654752440084436210484903;
const float GAUSSIAN_SCALE_FACTOR = 3.0 * sqrt(2.0 * PI) / 4.0;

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
    vec4 bounds = r.bounds + vec4(1.0, 1.0, -1.0, -1.0) * amount.wxyz;
    vec4 widths = max(r.widths - sign(r.widths) * amount.wyyw, 0.0);
    vec4 heights = max(r.heights - sign(r.heights) * amount.xxzz, 0.0);
    widths = min(widths, bounds.z - bounds.x);
    heights = min(heights, bounds.w - bounds.y);
    return RoundedRect(bounds, widths, heights);
}

float roundedRectCoverage(RoundedRect r, vec2 p) {
    vec2 fw = fwidth(p);
    float scale = max(fw.x, fw.y);
    return clamp(0.5 - roundedRectDistance(r, p) / scale, 0.0, 1.0);
}

float gauss(float x, float sigma) {
    float sigma2 = sigma * sigma;
    return 1.0 / sqrt(2.0 * PI * sigma2) * exp(-(x * x) / (2.0 * sigma2));
}

vec2 erf(vec2 x) {
    vec2 s = sign(x), a = abs(x);
    x = 1.0 + (0.278393 + (0.230389 + 0.078108 * (a * a)) * a) * a;
    x *= x;
    return s - s / (x * x);
}

float erfRange(vec2 x, float sigma) {
    vec2 fromTo = 0.5 - 0.5 * erf(x / (sigma * SQRT1_2));
    return fromTo.y - fromTo.x;
}

float ellipseX(vec2 ellipse, float y) {
    float scaled = y / ellipse.y;
    return ellipse.x * sqrt(1.0 - scaled * scaled);
}

float blurCorner(vec2 p, vec2 r, vec2 sigma) {
    if (min(r.x, r.y) <= 0.0) {
        return 0.0;
    }
    p /= sigma;
    r /= sigma;
    if (min(p.x, p.y) <= -2.95 || max(p.x - r.x, p.y - r.y) >= 2.95) {
        return 0.0;
    }
    float total = 0.0;
    float start = max(p.y - 3.0, 0.0);
    float end = min(p.y + 3.0, r.y);
    float step = (end - start) / 7.0;
    float y = start;
    for (int i = 0; i < 8; i++) {
        float x = r.x - ellipseX(r, r.y - y);
        total -= gauss(p.y - y, 1.0) * erfRange(vec2(-p.x, x - p.x), 1.0);
        y += step;
    }
    return step * total;
}

float blurRoundedRect(RoundedRect r, vec2 p, vec2 sigma) {
    float total = erfRange(r.bounds.xz - p.x, sigma.x) * erfRange(r.bounds.yw - p.y, sigma.y);
    total -= blurCorner(p - r.bounds.xy, cornerOf(r, 0), sigma);
    total -= blurCorner(vec2(r.bounds.z - p.x, p.y - r.bounds.y), cornerOf(r, 1), sigma);
    total -= blurCorner(r.bounds.zw - p, cornerOf(r, 2), sigma);
    total -= blurCorner(vec2(p.x - r.bounds.x, r.bounds.w - p.y), cornerOf(r, 3), sigma);
    return total;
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

float clipCoverage(vec2 p) {
    if (params.w < 0.5) {
        return 1.0;
    }
    if (params.w < 1.5) {
        vec2 fw = fwidth(p);
        vec4 pixel = vec4(p - 0.5 * fw, p + 0.5 * fw);
        vec4 overlap = vec4(max(clipRect.xy, pixel.xy), min(clipRect.zw, pixel.zw));
        vec2 size = max(overlap.zw - overlap.xy, 0.0) / fw;
        return size.x * size.y;
    }
    return roundedRectCoverage(RoundedRect(clipRect, clipWidths, clipHeights), p);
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
    vec4 previous = stops[2 * first];
    float previousOffset = stops[2 * first + 1].x;
    if (t < previousOffset) {
        return premultiply(previous);
    }
    for (int i = 1; i < count; i++) {
        vec4 next = stops[2 * (first + i)];
        float nextOffset = stops[2 * (first + i) + 1].x;
        if (t < nextOffset) {
            return premultiply(mix(previous, next, (t - previousOffset) / (nextOffset - previousOffset)));
        }
        previous = next;
        previousOffset = nextOffset;
    }
    return premultiply(previous);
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

void main() {
    RoundedRect shape = RoundedRect(outline, cornerWidths, cornerHeights);
    float kind = params.x;
    vec4 color0 = color;
    float alpha = 1.0;
    if (kind < 0.5) {
        alpha = roundedRectCoverage(shape, position);
    } else if (kind < 1.5) {
        alpha = texture(atlas, uv).a;
    } else if (kind < 2.5) {
        color0 = texture(atlas, uv) * color.a;
    } else if (kind < 3.5) {
        RoundedRect inside = roundedRectShrink(shape, edge);
        alpha = clamp(roundedRectCoverage(shape, position) - roundedRectCoverage(inside, position), 0.0, 1.0);
        if (params.y >= 0.0 && borderSide(shape, edge, position) != int(params.y + 0.5)) {
            alpha = 0.0;
        }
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
        alpha = cover * roundedRectCoverage(shape, position);
    } else if (kind > 5.5) {
        color0 = textureLod(group, uv, 0.0) * color.a;
    } else if (kind < 4.5) {
        float clipAlpha = 1.0 - roundedRectCoverage(shape, position);
        RoundedRect shadow = roundedRectShrink(shape, -vec4(edge.z));
        shadow.bounds += edge.xyxy;
        vec2 sigma = vec2(0.5 * edge.w);
        alpha = clipAlpha * blurRoundedRect(shadow, position, sigma);
    } else {
        float clipAlpha = roundedRectCoverage(shape, position);
        RoundedRect shadow = roundedRectShrink(shape, vec4(edge.z));
        shadow.bounds += edge.xyxy;
        vec2 sigma = vec2(0.5 * edge.w);
        alpha = clipAlpha * (1.0 - blurRoundedRect(shadow, position, sigma));
    }
    result = color0 * alpha * clipCoverage(position);
}
