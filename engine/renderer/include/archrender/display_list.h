#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace archrender {

// This is intentionally the ONE piece of engine/renderer that doesn't
// need a real GPU or display server to build and test: it's just a data
// structure describing what to draw, produced by layout and consumed by
// a real backend (gl/, vulkan/, metal/, d3d/) later. None of those
// backends exist yet; see their READMEs for why (this was built in a
// sandboxed environment with no GPU, no display server, and no way to
// install platform SDKs, so an actual graphics API backend could not be
// written and verified here in any meaningful way). This display list is
// the boundary a real backend would sit behind.

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 255;
    bool operator==(const Color& other) const {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }
};

struct Rect {
    float x = 0, y = 0, width = 0, height = 0;
    bool operator==(const Rect& other) const {
        return x == other.x && y == other.y && width == other.width && height == other.height;
    }
};

// A 2D affine transform: x' = a*x + c*y + e; y' = b*x + d*y + f. Matches
// the standard canvas/SVG matrix convention (and its `matrix(a,b,c,d,e,f)`
// parameter order).
struct Transform2D {
    float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;

    static Transform2D identity() { return Transform2D{}; }
    static Transform2D translate(float tx, float ty) { return Transform2D{1, 0, 0, 1, tx, ty}; }
    static Transform2D scale(float sx, float sy) { return Transform2D{sx, 0, 0, sy, 0, 0}; }

    void apply_to_point(float x, float y, float& out_x, float& out_y) const {
        out_x = a * x + c * y + e;
        out_y = b * x + d * y + f;
    }

    bool operator==(const Transform2D& other) const {
        return a == other.a && b == other.b && c == other.c && d == other.d && e == other.e &&
               f == other.f;
    }
};

// Returns the transform equivalent to applying `inner` first, then
// `outer`: compose(outer, inner).apply_to_point(p) == the same result as
// applying inner's transform to p, then outer's transform to that.
// This is what a real backend would use to combine a pushed transform
// with whatever was already in effect from an enclosing push_transform.
Transform2D compose(const Transform2D& outer, const Transform2D& inner);

enum class DisplayItemKind {
    DrawRect,
    DrawText,
    DrawImage,
    PushClip,
    PopClip,
    PushTransform,
    PopTransform,
    PushOpacity,
    PopOpacity,
};

struct DisplayItem {
    DisplayItemKind kind = DisplayItemKind::DrawRect;

    Rect rect;         // DrawRect, DrawImage, PushClip
    Color color;       // DrawRect, DrawText
    std::string text;  // DrawText

    // An opaque reference a real backend resolves to actual decoded
    // pixels; this layer never touches image bytes, matching how it
    // never touches font rendering or glyph shaping either.
    std::string image_id;      // DrawImage
    float font_size = 0;       // DrawText
    Transform2D transform;     // PushTransform
    float opacity = 1.0f;      // PushOpacity
};

// Builds a DisplayItem sequence with balance-checked push/pop pairs
// (clip, transform, opacity), the same "record the first error, keep
// going, let the caller decide whether to trust the result" approach
// used by Parser in engine/js.
class DisplayListBuilder {
public:
    void draw_rect(const Rect& rect, const Color& color);
    void draw_text(float x, float y, const std::string& text, float font_size, const Color& color);
    void draw_image(const Rect& rect, const std::string& image_id);

    void push_clip(const Rect& rect);
    void pop_clip();
    void push_transform(const Transform2D& transform);
    void pop_transform();
    void push_opacity(float opacity);
    void pop_opacity();

    bool had_error() const { return had_error_; }
    const std::string& error_message() const { return error_message_; }

    // Returns the accumulated items. Checks that every push has a
    // matching pop; if not, sets had_error() (unless something earlier
    // already did) but still returns whatever was recorded, so a caller
    // debugging the imbalance can inspect it.
    const std::vector<DisplayItem>& build();

private:
    void fail(const std::string& message);

    std::vector<DisplayItem> items_;
    int clip_depth_ = 0;
    int transform_depth_ = 0;
    int opacity_depth_ = 0;
    bool had_error_ = false;
    std::string error_message_;
};

// Renders the list as indented text, for manual inspection and for tests
// that want a compact way to assert on shape.
std::string dump(const std::vector<DisplayItem>& items);

}  // namespace archrender
