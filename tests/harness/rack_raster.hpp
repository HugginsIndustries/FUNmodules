// rack_raster.hpp: a nanovg context whose back end draws into an image in memory as nanovg's GL back end draws in
// Rack, so the harness can draw an SVG through Rack's own nanosvg parse and svgDraw and see what Rack shows, which an
// SVG renderer such as rsvg-convert can differ from.
// - Rack 2.6.6 creates its nanovg contexts with NVG_ANTIALIAS alone (src/window/Window.cpp,
//   https://github.com/VCVRack/Rack/blob/v2.6.6/src/window/Window.cpp), so this draws as the SDK's
//   dep/include/nanovg_gl.h does with that flag:
//   - a fill's triangle fans counted into the stencil, front faces up and back faces down, its antialiased fringe where
//     the stencil is clear, then its bounding quad where it isn't, clearing it (glnvg__fill);
//   - a fill of one convex path, its fan and its fringe at once (glnvg__convexFill);
//   - a stroke's triangle strips (glnvg__stroke, without NVG_STENCIL_STROKES);
//   - back faces culled outside the stencil pass, a front face counter-clockwise once the vertex shader turns y up;
//   - each pixel shaded as the fragment shader shades it: the paint's box gradient, the stroke mask, the scissor,
//     premultiplied, and blended by the paint's composite operation.
// - It samples each pixel once, at its centre, as GL draws without multisampling. Images and text draw nothing.
// - The frame is drawn with a device pixel ratio of 1, so nanovg's fringe is one pixel, as in Rack's framebuffers,
//   whose pixel ratio maps one fringe to one of their pixels (src/widget/FramebufferWidget.cpp, beside Window.cpp).
#pragma once
#include <nanovg.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

// libRack exports stb_image_write's PNG writer as a C function, which the SDK's header declares without extern "C"
extern "C" int stbi_write_png(char const* filename, int w, int h, int comp, const void* data, int stride_in_bytes);

struct RackRaster {
    int width, height;
    std::vector<float> pixels;                 // premultiplied RGBA, 4 floats a pixel, row by row from the top
    std::vector<unsigned char> stencil;
    NVGcontext* vg = nullptr;

    // A frame `width` by `height` pixels, filled with `background`
    RackRaster(int width, int height, NVGcolor background) : width(width), height(height), pixels(4 * width * height), stencil(width * height) {
        for (int i = 0; i < width * height; ++i) {
            pixels[4 * i + 0] = background.r * background.a;
            pixels[4 * i + 1] = background.g * background.a;
            pixels[4 * i + 2] = background.b * background.a;
            pixels[4 * i + 3] = background.a;
        }
        NVGparams params;
        std::memset(&params, 0, sizeof(params));
        params.userPtr = this;
        params.edgeAntiAlias = 1;
        params.renderCreate = [](void*, void*) { return 1; };
        params.renderCreateTexture = [](void*, int, int, int, int, const unsigned char*) { return 1; };
        params.renderDeleteTexture = [](void*, int) { return 1; };
        params.renderUpdateTexture = [](void*, int, int, int, int, int, const unsigned char*) { return 1; };
        params.renderGetTextureSize = [](void*, int, int* w, int* h) {
            *w = *h = 512;
            return 1;
        };
        params.renderViewport = [](void*, float, float, float) {};
        params.renderCancel = [](void*) {};
        params.renderFlush = [](void*) {};
        params.renderFill = [](void* self, NVGpaint* paint, NVGcompositeOperationState blend, NVGscissor* scissor, float fringe,
                               const float* bounds, const NVGpath* paths, int npaths) {
            static_cast<RackRaster*>(self)->fill(*paint, blend, *scissor, fringe, bounds, paths, npaths);
        };
        params.renderStroke = [](void* self, NVGpaint* paint, NVGcompositeOperationState blend, NVGscissor* scissor, float fringe,
                                 float strokeWidth, const NVGpath* paths, int npaths) {
            static_cast<RackRaster*>(self)->stroke(*paint, blend, *scissor, fringe, strokeWidth, paths, npaths);
        };
        params.renderTriangles = [](void*, NVGpaint*, NVGcompositeOperationState, NVGscissor*, const NVGvertex*, int, float) {};
        params.renderDelete = [](void*) {};
        vg = nvgCreateInternal(&params, nullptr);
        nvgBeginFrame(vg, (float)width, (float)height, 1.f);
    }
    ~RackRaster() {
        nvgCancelFrame(vg);
        nvgDeleteInternal(vg);
    }
    RackRaster(const RackRaster&) = delete;
    RackRaster& operator=(const RackRaster&) = delete;

    // Writes the frame to `path` as an opaque PNG, false if it can't
    bool writePng(const std::string& path) const {
        std::vector<unsigned char> rgb(3 * width * height);
        for (int i = 0; i < width * height; ++i)
            for (int c = 0; c < 3; ++c) rgb[3 * i + c] = (unsigned char)std::lround(clamp01(pixels[4 * i + c]) * 255.f);
        return stbi_write_png(path.c_str(), width, height, 3, rgb.data(), 3 * width) != 0;
    }

private:
    // The fragment shader's uniforms for one draw (glnvg__convertPaint)
    struct Frag {
        float paintMat[6], scissorMat[6], scissorExt[2], scissorScale[2], extent[2];
        float radius, feather, strokeMult, strokeThr;
        NVGcolor inner, outer;                 // premultiplied
    };

    static float clamp01(float v) { return std::min(1.f, std::max(0.f, v)); }
    static NVGcolor premultiplied(NVGcolor c) {
        c.r *= c.a;
        c.g *= c.a;
        c.b *= c.a;
        return c;
    }
    static Frag convertPaint(const NVGpaint& paint, const NVGscissor& scissor, float width, float fringe, float strokeThr) {
        Frag f;
        std::memset(&f, 0, sizeof(f));
        f.inner = premultiplied(paint.innerColor);
        f.outer = premultiplied(paint.outerColor);
        if (scissor.extent[0] < -0.5f || scissor.extent[1] < -0.5f) {
            f.scissorExt[0] = f.scissorExt[1] = f.scissorScale[0] = f.scissorScale[1] = 1.f;
        }
        else {
            nvgTransformInverse(f.scissorMat, scissor.xform);
            f.scissorExt[0] = scissor.extent[0];
            f.scissorExt[1] = scissor.extent[1];
            f.scissorScale[0] = std::sqrt(scissor.xform[0] * scissor.xform[0] + scissor.xform[2] * scissor.xform[2]) / fringe;
            f.scissorScale[1] = std::sqrt(scissor.xform[1] * scissor.xform[1] + scissor.xform[3] * scissor.xform[3]) / fringe;
        }
        f.extent[0] = paint.extent[0];
        f.extent[1] = paint.extent[1];
        f.strokeMult = (width * 0.5f + fringe * 0.5f) / fringe;
        f.strokeThr = strokeThr;
        f.radius = paint.radius;
        f.feather = paint.feather;
        nvgTransformInverse(f.paintMat, paint.xform);
        return f;
    }

    // The fragment shader's colour at pixel centre (x, y) with texture coordinates (u, v), premultiplied; false where it
    // discards the pixel
    static bool shade(const Frag& f, float x, float y, float u, float v, float out[4]) {
        auto apply = [](const float* m, float x, float y, float& ox, float& oy) {
            ox = m[0] * x + m[2] * y + m[4];
            oy = m[1] * x + m[3] * y + m[5];
        };
        float sx, sy;
        apply(f.scissorMat, x, y, sx, sy);
        sx = 0.5f - (std::fabs(sx) - f.scissorExt[0]) * f.scissorScale[0];
        sy = 0.5f - (std::fabs(sy) - f.scissorExt[1]) * f.scissorScale[1];
        const float scissor = clamp01(sx) * clamp01(sy);
        const float strokeAlpha = std::min(1.f, (1.f - std::fabs(u * 2.f - 1.f)) * f.strokeMult) * std::min(1.f, v);
        if (strokeAlpha < f.strokeThr) return false;
        float px, py;
        apply(f.paintMat, x, y, px, py);
        // sdroundrect
        const float ex = f.extent[0] - f.radius, ey = f.extent[1] - f.radius;
        const float dx = std::fabs(px) - ex, dy = std::fabs(py) - ey;
        const float sd = std::min(std::max(dx, dy), 0.f) + std::hypot(std::max(dx, 0.f), std::max(dy, 0.f)) - f.radius;
        const float d = clamp01((sd + f.feather * 0.5f) / f.feather);
        const float k = strokeAlpha * scissor;
        out[0] = (f.inner.r + (f.outer.r - f.inner.r) * d) * k;
        out[1] = (f.inner.g + (f.outer.g - f.inner.g) * d) * k;
        out[2] = (f.inner.b + (f.outer.b - f.inner.b) * d) * k;
        out[3] = (f.inner.a + (f.outer.a - f.inner.a) * d) * k;
        return true;
    }

    // Blends premultiplied `src` into the pixel at `i` by `blend`, as GL blends into an 8-bit-per-channel framebuffer,
    // which clamps the shader's output and the sum
    void blendInto(int i, const float src[4], const NVGcompositeOperationState& blend) {
        float* dst = &pixels[4 * i];
        float s[4], d[4];
        for (int c = 0; c < 4; ++c) {
            s[c] = clamp01(src[c]);
            d[c] = dst[c];
        }
        auto factor = [&](int f, int c) -> float {
            switch (f) {
                case NVG_ZERO: return 0.f;
                case NVG_ONE: return 1.f;
                case NVG_SRC_COLOR: return s[c];
                case NVG_ONE_MINUS_SRC_COLOR: return 1.f - s[c];
                case NVG_DST_COLOR: return d[c];
                case NVG_ONE_MINUS_DST_COLOR: return 1.f - d[c];
                case NVG_SRC_ALPHA: return s[3];
                case NVG_ONE_MINUS_SRC_ALPHA: return 1.f - s[3];
                case NVG_DST_ALPHA: return d[3];
                case NVG_ONE_MINUS_DST_ALPHA: return 1.f - d[3];
                case NVG_SRC_ALPHA_SATURATE: return c == 3 ? 1.f : std::min(s[3], 1.f - d[3]);
            }
            return 0.f;
        };
        for (int c = 0; c < 3; ++c) dst[c] = clamp01(s[c] * factor(blend.srcRGB, c) + d[c] * factor(blend.dstRGB, c));
        dst[3] = clamp01(s[3] * factor(blend.srcAlpha, 3) + d[3] * factor(blend.dstAlpha, 3));
    }

    // Calls `pixel(index, u, v, front)` for each pixel whose centre triangle (a, b, c) covers, u and v interpolated, or
    // nothing for a back face when `cull`. A front face is counter-clockwise with y up, so clockwise in nanovg's
    // y-down frame, by the sign of its area here. A centre on an edge two triangles share is drawn once.
    template <typename F>
    void triangle(const NVGvertex& a, const NVGvertex& b, const NVGvertex& c, bool cull, F&& pixel) {
        const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (area == 0.f) return;
        const bool front = area < 0.f;
        if (cull && !front) return;
        const NVGvertex* p0 = &a;
        const NVGvertex* p1 = front ? &c : &b;
        const NVGvertex* p2 = front ? &b : &c;
        const float twice = std::fabs(area);
        // Edge (p, q)'s function at (x, y), positive inside; on the edge, inside only for a top or left edge
        auto edge = [](const NVGvertex* p, const NVGvertex* q, float x, float y) { return (q->x - p->x) * (y - p->y) - (q->y - p->y) * (x - p->x); };
        auto owns = [](const NVGvertex* p, const NVGvertex* q) { return q->y < p->y || (q->y == p->y && q->x > p->x); };
        const int x0 = std::max(0, (int)std::floor(std::min({a.x, b.x, c.x}) - 0.5f));
        const int x1 = std::min(width - 1, (int)std::ceil(std::max({a.x, b.x, c.x}) - 0.5f));
        const int y0 = std::max(0, (int)std::floor(std::min({a.y, b.y, c.y}) - 0.5f));
        const int y1 = std::min(height - 1, (int)std::ceil(std::max({a.y, b.y, c.y}) - 0.5f));
        const bool own0 = owns(p1, p2), own1 = owns(p2, p0), own2 = owns(p0, p1);
        for (int y = y0; y <= y1; ++y) {
            const float cy = (float)y + 0.5f;
            for (int x = x0; x <= x1; ++x) {
                const float cx = (float)x + 0.5f;
                const float w0 = edge(p1, p2, cx, cy), w1 = edge(p2, p0, cx, cy), w2 = edge(p0, p1, cx, cy);
                if (w0 < 0.f || w1 < 0.f || w2 < 0.f) continue;
                if ((w0 == 0.f && !own0) || (w1 == 0.f && !own1) || (w2 == 0.f && !own2)) continue;
                const float l0 = w0 / twice, l1 = w1 / twice, l2 = w2 / twice;
                pixel(y * width + x, l0 * p0->u + l1 * p1->u + l2 * p2->u, l0 * p0->v + l1 * p1->v + l2 * p2->v, front);
            }
        }
    }
    template <typename F>
    void fan(const NVGvertex* v, int n, bool cull, F&& pixel) {
        for (int i = 1; i + 1 < n; ++i) triangle(v[0], v[i], v[i + 1], cull, pixel);
    }
    template <typename F>
    void strip(const NVGvertex* v, int n, bool cull, F&& pixel) {
        for (int i = 0; i + 2 < n; ++i) {
            if (i % 2 == 0) triangle(v[i], v[i + 1], v[i + 2], cull, pixel);
            else triangle(v[i + 1], v[i], v[i + 2], cull, pixel);
        }
    }
    // A pixel's centre, from its index
    float centreX(int i) const { return (float)(i % width) + 0.5f; }
    float centreY(int i) const { return (float)(i / width) + 0.5f; }

    void fill(const NVGpaint& paint, const NVGcompositeOperationState& blend, const NVGscissor& scissor, float fringe, const float* bounds,
              const NVGpath* paths, int npaths) {
        const Frag f = convertPaint(paint, scissor, fringe, fringe, -1.f);
        auto draw = [&](int i, float u, float v, bool) {
            float color[4];
            if (shade(f, centreX(i), centreY(i), u, v, color)) blendInto(i, color, blend);
        };
        if (npaths == 1 && paths[0].convex) {
            fan(paths[0].fill, paths[0].nfill, true, draw);
            if (paths[0].nstroke > 0) strip(paths[0].stroke, paths[0].nstroke, true, draw);
            return;
        }
        // The shapes into the stencil, wrapping
        for (int p = 0; p < npaths; ++p)
            fan(paths[p].fill, paths[p].nfill, false, [&](int i, float, float, bool front) { stencil[i] = (unsigned char)(stencil[i] + (front ? 1 : -1)); });
        // The fringes where the stencil is clear
        for (int p = 0; p < npaths; ++p)
            strip(paths[p].stroke, paths[p].nstroke, true, [&](int i, float u, float v, bool front) {
                if (stencil[i] == 0) draw(i, u, v, front);
            });
        // The cover where it isn't, clearing it
        NVGvertex quad[4] = {{bounds[2], bounds[3], 0.5f, 1.f}, {bounds[2], bounds[1], 0.5f, 1.f}, {bounds[0], bounds[3], 0.5f, 1.f},
                             {bounds[0], bounds[1], 0.5f, 1.f}};
        strip(quad, 4, true, [&](int i, float u, float v, bool front) {
            if (stencil[i] != 0) draw(i, u, v, front);
            stencil[i] = 0;
        });
    }

    void stroke(const NVGpaint& paint, const NVGcompositeOperationState& blend, const NVGscissor& scissor, float fringe, float strokeWidth,
                const NVGpath* paths, int npaths) {
        const Frag f = convertPaint(paint, scissor, strokeWidth, fringe, -1.f);
        for (int p = 0; p < npaths; ++p)
            strip(paths[p].stroke, paths[p].nstroke, true, [&](int i, float u, float v, bool) {
                float color[4];
                if (shade(f, centreX(i), centreY(i), u, v, color)) blendInto(i, color, blend);
            });
    }
};
