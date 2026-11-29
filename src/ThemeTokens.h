#pragma once

#include <QColor>

namespace ThemeTokens
{
inline constexpr char Canvas[] = "#0A0B0D";
inline constexpr char ArtworkOverlay[] = "rgba(10, 11, 13, 0.82)";
inline constexpr char RowHover[] = "rgba(255, 255, 255, 0.04)";
inline constexpr char Hairline[] = "rgba(255, 255, 255, 0.07)";
inline constexpr char TextPrimary[] = "#F4F5F7";
inline constexpr char TextMuted[] = "#7A808A";
inline constexpr char AccentPlayhead[] = "#7DD3FC";
inline constexpr char UiFont[] = "Segoe UI";
inline constexpr char MonospaceFont[] = "Cascadia Mono";

inline const QColor AccentPlayheadColor(0x7D, 0xD3, 0xFC);
inline const QColor TextMutedColor(0x7A, 0x80, 0x8A);
}
