#include "archrender/display_list.h"

#include <sstream>

namespace archrender {

Transform2D compose(const Transform2D& outer, const Transform2D& inner) {
    Transform2D result;
    result.a = outer.a * inner.a + outer.c * inner.b;
    result.b = outer.b * inner.a + outer.d * inner.b;
    result.c = outer.a * inner.c + outer.c * inner.d;
    result.d = outer.b * inner.c + outer.d * inner.d;
    result.e = outer.a * inner.e + outer.c * inner.f + outer.e;
    result.f = outer.b * inner.e + outer.d * inner.f + outer.f;
    return result;
}

void DisplayListBuilder::fail(const std::string& message) {
    if (had_error_) return;
    had_error_ = true;
    error_message_ = message;
}

void DisplayListBuilder::draw_rect(const Rect& rect, const Color& color) {
    DisplayItem item;
    item.kind = DisplayItemKind::DrawRect;
    item.rect = rect;
    item.color = color;
    items_.push_back(item);
}

void DisplayListBuilder::draw_text(float x, float y, const std::string& text, float font_size,
                                    const Color& color) {
    DisplayItem item;
    item.kind = DisplayItemKind::DrawText;
    item.rect = Rect{x, y, 0, 0};
    item.text = text;
    item.font_size = font_size;
    item.color = color;
    items_.push_back(item);
}

void DisplayListBuilder::draw_image(const Rect& rect, const std::string& image_id) {
    DisplayItem item;
    item.kind = DisplayItemKind::DrawImage;
    item.rect = rect;
    item.image_id = image_id;
    items_.push_back(item);
}

void DisplayListBuilder::push_clip(const Rect& rect) {
    DisplayItem item;
    item.kind = DisplayItemKind::PushClip;
    item.rect = rect;
    items_.push_back(item);
    clip_depth_++;
}

void DisplayListBuilder::pop_clip() {
    if (clip_depth_ == 0) {
        fail("pop_clip() with no matching push_clip()");
        return;
    }
    clip_depth_--;
    DisplayItem item;
    item.kind = DisplayItemKind::PopClip;
    items_.push_back(item);
}

void DisplayListBuilder::push_transform(const Transform2D& transform) {
    DisplayItem item;
    item.kind = DisplayItemKind::PushTransform;
    item.transform = transform;
    items_.push_back(item);
    transform_depth_++;
}

void DisplayListBuilder::pop_transform() {
    if (transform_depth_ == 0) {
        fail("pop_transform() with no matching push_transform()");
        return;
    }
    transform_depth_--;
    DisplayItem item;
    item.kind = DisplayItemKind::PopTransform;
    items_.push_back(item);
}

void DisplayListBuilder::push_opacity(float opacity) {
    DisplayItem item;
    item.kind = DisplayItemKind::PushOpacity;
    item.opacity = opacity;
    items_.push_back(item);
    opacity_depth_++;
}

void DisplayListBuilder::pop_opacity() {
    if (opacity_depth_ == 0) {
        fail("pop_opacity() with no matching push_opacity()");
        return;
    }
    opacity_depth_--;
    DisplayItem item;
    item.kind = DisplayItemKind::PopOpacity;
    items_.push_back(item);
}

const std::vector<DisplayItem>& DisplayListBuilder::build() {
    if (clip_depth_ != 0) {
        fail("unbalanced push_clip()/pop_clip(): " + std::to_string(clip_depth_) + " still open");
    } else if (transform_depth_ != 0) {
        fail("unbalanced push_transform()/pop_transform(): " + std::to_string(transform_depth_) +
             " still open");
    } else if (opacity_depth_ != 0) {
        fail("unbalanced push_opacity()/pop_opacity(): " + std::to_string(opacity_depth_) +
             " still open");
    }
    return items_;
}

namespace {

std::string rect_to_string(const Rect& r) {
    std::ostringstream out;
    out << "(" << r.x << "," << r.y << " " << r.width << "x" << r.height << ")";
    return out.str();
}

std::string color_to_string(const Color& c) {
    std::ostringstream out;
    out << "rgba(" << static_cast<int>(c.r) << "," << static_cast<int>(c.g) << ","
        << static_cast<int>(c.b) << "," << static_cast<int>(c.a) << ")";
    return out.str();
}

}  // namespace

std::string dump(const std::vector<DisplayItem>& items) {
    std::ostringstream out;
    int indent = 0;
    auto write_indent = [&]() {
        for (int i = 0; i < indent; i++) out << "  ";
    };

    for (const auto& item : items) {
        switch (item.kind) {
            case DisplayItemKind::DrawRect:
                write_indent();
                out << "DrawRect " << rect_to_string(item.rect) << " " << color_to_string(item.color)
                    << "\n";
                break;
            case DisplayItemKind::DrawText:
                write_indent();
                out << "DrawText (" << item.rect.x << "," << item.rect.y << ") \"" << item.text
                    << "\" size=" << item.font_size << " " << color_to_string(item.color) << "\n";
                break;
            case DisplayItemKind::DrawImage:
                write_indent();
                out << "DrawImage " << rect_to_string(item.rect) << " id=" << item.image_id << "\n";
                break;
            case DisplayItemKind::PushClip:
                write_indent();
                out << "PushClip " << rect_to_string(item.rect) << "\n";
                indent++;
                break;
            case DisplayItemKind::PopClip:
                indent--;
                write_indent();
                out << "PopClip\n";
                break;
            case DisplayItemKind::PushTransform:
                write_indent();
                out << "PushTransform [" << item.transform.a << " " << item.transform.b << " "
                    << item.transform.c << " " << item.transform.d << " " << item.transform.e << " "
                    << item.transform.f << "]\n";
                indent++;
                break;
            case DisplayItemKind::PopTransform:
                indent--;
                write_indent();
                out << "PopTransform\n";
                break;
            case DisplayItemKind::PushOpacity:
                write_indent();
                out << "PushOpacity " << item.opacity << "\n";
                indent++;
                break;
            case DisplayItemKind::PopOpacity:
                indent--;
                write_indent();
                out << "PopOpacity\n";
                break;
        }
    }
    return out.str();
}

}  // namespace archrender
