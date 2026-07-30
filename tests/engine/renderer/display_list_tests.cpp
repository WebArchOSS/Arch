#include "archrender/display_list.h"

#include "micro_test.h"

using archrender::Color;
using archrender::compose;
using archrender::DisplayItemKind;
using archrender::DisplayListBuilder;
using archrender::Rect;
using archrender::Transform2D;

namespace {

void test_identity_transform_is_a_no_op() {
    Transform2D id = Transform2D::identity();
    float x, y;
    id.apply_to_point(3, 7, x, y);
    CHECK_EQ(x, 3.0f);
    CHECK_EQ(y, 7.0f);
}

void test_translate() {
    Transform2D t = Transform2D::translate(10, -5);
    float x, y;
    t.apply_to_point(1, 1, x, y);
    CHECK_EQ(x, 11.0f);
    CHECK_EQ(y, -4.0f);
}

void test_scale() {
    Transform2D s = Transform2D::scale(2, 3);
    float x, y;
    s.apply_to_point(4, 5, x, y);
    CHECK_EQ(x, 8.0f);
    CHECK_EQ(y, 15.0f);
}

void test_compose_applies_inner_first_then_outer() {
    // translate(10,0) then scale(2,2): (1,1) -> (11,1) -> (22,2).
    Transform2D translate = Transform2D::translate(10, 0);
    Transform2D scale = Transform2D::scale(2, 2);
    Transform2D combined = compose(scale, translate);
    float x, y;
    combined.apply_to_point(1, 1, x, y);
    CHECK_EQ(x, 22.0f);
    CHECK_EQ(y, 2.0f);
}

void test_compose_order_matters() {
    // scale(2,2) then translate(10,0): (1,1) -> (2,2) -> (12,2). Different
    // from the previous test's (22,2), confirming order isn't accidentally
    // symmetric.
    Transform2D translate = Transform2D::translate(10, 0);
    Transform2D scale = Transform2D::scale(2, 2);
    Transform2D combined = compose(translate, scale);
    float x, y;
    combined.apply_to_point(1, 1, x, y);
    CHECK_EQ(x, 12.0f);
    CHECK_EQ(y, 2.0f);
}

void test_compose_with_identity_is_a_no_op() {
    Transform2D s = Transform2D::scale(3, 4);
    Transform2D combined = compose(s, Transform2D::identity());
    CHECK(combined == s);
    Transform2D combined2 = compose(Transform2D::identity(), s);
    CHECK(combined2 == s);
}

void test_builder_records_draw_calls_in_order() {
    DisplayListBuilder builder;
    builder.draw_rect(Rect{0, 0, 10, 10}, Color{255, 0, 0, 255});
    builder.draw_text(1, 2, "hi", 12, Color{0, 0, 0, 255});
    const auto& items = builder.build();
    CHECK(!builder.had_error());
    REQUIRE_EQ(items.size(), size_t(2));
    CHECK(items[0].kind == DisplayItemKind::DrawRect);
    CHECK(items[0].rect == (Rect{0, 0, 10, 10}));
    CHECK(items[1].kind == DisplayItemKind::DrawText);
    CHECK_EQ(items[1].text, "hi");
}

void test_balanced_clip_transform_opacity_no_error() {
    DisplayListBuilder builder;
    builder.push_clip(Rect{0, 0, 100, 100});
    builder.push_transform(Transform2D::translate(1, 1));
    builder.push_opacity(0.5f);
    builder.draw_rect(Rect{}, Color{});
    builder.pop_opacity();
    builder.pop_transform();
    builder.pop_clip();
    builder.build();
    CHECK(!builder.had_error());
}

void test_nested_clips_are_independently_balanced() {
    DisplayListBuilder builder;
    builder.push_clip(Rect{0, 0, 10, 10});
    builder.push_clip(Rect{1, 1, 5, 5});
    builder.pop_clip();
    builder.pop_clip();
    builder.build();
    CHECK(!builder.had_error());
}

void test_pop_clip_without_push_is_an_error() {
    DisplayListBuilder builder;
    builder.pop_clip();
    CHECK(builder.had_error());
    CHECK(!builder.error_message().empty());
}

void test_unbalanced_push_clip_is_an_error_at_build() {
    DisplayListBuilder builder;
    builder.push_clip(Rect{0, 0, 1, 1});
    builder.build();
    CHECK(builder.had_error());
}

void test_unbalanced_transform_is_an_error() {
    DisplayListBuilder builder;
    builder.push_transform(Transform2D::identity());
    builder.build();
    CHECK(builder.had_error());
}

void test_unbalanced_opacity_is_an_error() {
    DisplayListBuilder builder;
    builder.pop_opacity();
    CHECK(builder.had_error());
}

void test_dump_shows_nesting_via_indentation() {
    DisplayListBuilder builder;
    builder.push_clip(Rect{0, 0, 10, 10});
    builder.draw_rect(Rect{1, 1, 2, 2}, Color{});
    builder.pop_clip();
    std::string text = dump(builder.build());
    CHECK(text.find("PushClip") != std::string::npos);
    CHECK(text.find("  DrawRect") != std::string::npos);  // indented one level
    CHECK(text.find("PopClip") != std::string::npos);
}

}  // namespace

int main() {
    RUN_TEST(test_identity_transform_is_a_no_op);
    RUN_TEST(test_translate);
    RUN_TEST(test_scale);
    RUN_TEST(test_compose_applies_inner_first_then_outer);
    RUN_TEST(test_compose_order_matters);
    RUN_TEST(test_compose_with_identity_is_a_no_op);
    RUN_TEST(test_builder_records_draw_calls_in_order);
    RUN_TEST(test_balanced_clip_transform_opacity_no_error);
    RUN_TEST(test_nested_clips_are_independently_balanced);
    RUN_TEST(test_pop_clip_without_push_is_an_error);
    RUN_TEST(test_unbalanced_push_clip_is_an_error_at_build);
    RUN_TEST(test_unbalanced_transform_is_an_error);
    RUN_TEST(test_unbalanced_opacity_is_an_error);
    RUN_TEST(test_dump_shows_nesting_via_indentation);

    int failures = archtest::failure_count();
    if (failures == 0) {
        std::fprintf(stderr, "All tests passed.\n");
        return 0;
    }
    std::fprintf(stderr, "%d check(s) failed.\n", failures);
    return 1;
}
