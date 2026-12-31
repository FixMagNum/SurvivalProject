#pragma once

#include <cmath>

inline constexpr float uiScale = 1.5f;
inline constexpr float slotSize = 50.0f * uiScale;
inline constexpr float slotPadding = 4.0f * uiScale;
inline constexpr float slotMargin = 6.0f * uiScale;
inline constexpr float slotCountInsetY = 4.0f * uiScale;
inline constexpr float slotNumberScale = 0.4f * uiScale;
inline constexpr float slotHighlightBorder = 2.0f * uiScale;
inline constexpr float hotbarBottomOffset = 16.0f;

inline float GridWidth(int cols)
{
    return float(cols * slotSize + (cols - 1) * slotPadding);
}

inline float GridHeight(int rows)
{
    return float(rows * slotSize + (rows - 1) * slotPadding);
}

inline float StartX(float width)
{
    return (-width / 2.0f) + (slotSize / 2.0f);
}

inline float StartY(float height)
{
    return (-height / 2.0f) + (slotSize / 2.0f);
}

inline float HotbarStartY(float screenHeight)
{
    return StartY(screenHeight) + hotbarBottomOffset;
}

inline int FindSlotAt(float mouseX, float mouseY, int cols, int rows, float startX, float startY)
{
    float halfSlot = slotSize / 2.0f;

    for (int row = 0; row < rows; row++)
    {
        for (int col = 0; col < cols; col++)
        {
            float cx = startX + col * (slotSize + slotPadding);
            float cy = startY + row * (slotSize + slotPadding);

            if (std::abs(mouseX - cx) <= halfSlot && std::abs(mouseY - cy) <= halfSlot) return row * cols + col;
        }
    }
    return -1;
}