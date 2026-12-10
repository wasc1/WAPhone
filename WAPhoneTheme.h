#pragma once

namespace WAPhoneTheme
{
	bool IsDark();
	void SetDark(bool dark);

	COLORREF Window();
	COLORREF Surface();
	COLORREF SurfaceHover();
	COLORREF SurfacePressed();
	COLORREF Border();
	COLORREF Text();
	COLORREF MutedText();
	COLORREF Accent();
	COLORREF AccentText();
	COLORREF DisabledSurface();
	COLORREF DisabledText();
	COLORREF Success();
	COLORREF Danger();

	HBRUSH WindowBrush();
}
