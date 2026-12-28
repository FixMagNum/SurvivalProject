#pragma once

inline float MouseToCenteredPixelY(float mouseY, float screenHeight) noexcept
{
	return (screenHeight * 0.5f) - mouseY;
}

inline float MouseToCenteredPixelX(float mouseX, float screenWidth) noexcept
{
	return mouseX - (screenWidth * 0.5f);
}

inline float FlipScreenY(float y, float screenHeight) noexcept
{
	return screenHeight - y;
}