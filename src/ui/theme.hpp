#pragma once
#include <ftxui/screen/color.hpp>

// The only file with colour values.
namespace algoviz::theme {

inline ftxui::Color Accent() { return ftxui::Color::RGB(137, 180, 250); }
inline ftxui::Color Text() { return ftxui::Color::RGB(205, 214, 244); }
inline ftxui::Color Dim() { return ftxui::Color::RGB(127, 132, 156); }
inline ftxui::Color Compare() { return ftxui::Color::RGB(249, 226, 175); }
inline ftxui::Color Swap() { return ftxui::Color::RGB(243, 139, 168); }
inline ftxui::Color Sorted() { return ftxui::Color::RGB(166, 227, 161); }
inline ftxui::Color Mark() { return ftxui::Color::RGB(203, 166, 247); }
// One colour per panel, as btop does.
inline ftxui::Color ListBox() { return ftxui::Color::RGB(148, 226, 213); }
inline ftxui::Color InfoBox() { return ftxui::Color::RGB(250, 179, 135); }
inline ftxui::Color Selected() { return ftxui::Color::RGB(49, 50, 68); }
// Gradient by value, 0..99: teal to lavender.
inline ftxui::Color Bar(int value) {
  return ftxui::Color::RGB(116 + value * 64 / 99, 199 - value * 9 / 99, 236 + value * 18 / 99);
}

}  // namespace algoviz::theme
