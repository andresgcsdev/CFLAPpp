#pragma once

#include <windows.h>

namespace cflap::ui::colors {

inline constexpr COLORREF canvas = RGB(24, 26, 31);
inline constexpr COLORREF toolbar = RGB(29, 32, 38);
inline constexpr COLORREF panel = RGB(34, 37, 43);
inline constexpr COLORREF field = RGB(45, 49, 57);
inline constexpr COLORREF button = RGB(49, 54, 63);
inline constexpr COLORREF buttonHover = RGB(63, 72, 86);
inline constexpr COLORREF buttonPressed = RGB(42, 91, 145);
inline constexpr COLORREF border = RGB(67, 73, 84);
inline constexpr COLORREF text = RGB(230, 233, 239);
inline constexpr COLORREF mutedText = RGB(164, 172, 185);
inline constexpr COLORREF accent = RGB(86, 164, 255);
inline constexpr COLORREF stateFill = RGB(43, 48, 57);
inline constexpr COLORREF stateSelected = RGB(39, 67, 98);
inline constexpr COLORREF grid = RGB(43, 47, 55);
inline constexpr COLORREF transition = RGB(178, 188, 202);

} // namespace cflap::ui::colors
