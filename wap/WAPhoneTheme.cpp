#include "stdafx.h"
#include "wap/WAPhoneTheme.h"

namespace
{
	bool g_dark = false;
	CBrush g_windowBrush;
	COLORREF g_windowBrushColor = CLR_INVALID;
}

namespace WAPhoneTheme
{
	bool IsDark()
	{
		return g_dark;
	}

	void SetDark(bool dark)
	{
		g_dark = dark;
	}

	COLORREF Window()
	{
		return g_dark ? RGB(15, 23, 42) : RGB(248, 250, 252);
	}

	COLORREF Surface()
	{
		return g_dark ? RGB(30, 41, 59) : RGB(255, 255, 255);
	}

	COLORREF SurfaceHover()
	{
		return g_dark ? RGB(51, 65, 85) : RGB(239, 246, 255);
	}

	COLORREF SurfacePressed()
	{
		return g_dark ? RGB(37, 99, 235) : RGB(219, 234, 254);
	}

	COLORREF Border()
	{
		return g_dark ? RGB(71, 85, 105) : RGB(214, 222, 232);
	}

	COLORREF Text()
	{
		return g_dark ? RGB(241, 245, 249) : RGB(15, 23, 42);
	}

	COLORREF MutedText()
	{
		return g_dark ? RGB(148, 163, 184) : RGB(100, 116, 139);
	}

	COLORREF Accent()
	{
		return g_dark ? RGB(59, 130, 246) : RGB(37, 99, 235);
	}

	COLORREF AccentText()
	{
		return RGB(255, 255, 255);
	}

	COLORREF DisabledSurface()
	{
		return g_dark ? RGB(51, 65, 85) : RGB(226, 232, 240);
	}

	COLORREF DisabledText()
	{
		return g_dark ? RGB(100, 116, 139) : RGB(100, 116, 139);
	}

	COLORREF Success()
	{
		return g_dark ? RGB(34, 197, 94) : RGB(22, 163, 74);
	}

	COLORREF Danger()
	{
		return g_dark ? RGB(248, 113, 113) : RGB(220, 38, 38);
	}

	HBRUSH WindowBrush()
	{
		COLORREF color = Window();
		if (!g_windowBrush.GetSafeHandle() || g_windowBrushColor != color) {
			if (g_windowBrush.GetSafeHandle()) {
				g_windowBrush.DeleteObject();
			}
			g_windowBrush.CreateSolidBrush(color);
			g_windowBrushColor = color;
		}
		return (HBRUSH)g_windowBrush.GetSafeHandle();
	}

	HBRUSH CtlColor(CDC* pDC, UINT nCtlColor, HBRUSH defaultBrush)
	{
		if (nCtlColor == CTLCOLOR_DLG || nCtlColor == CTLCOLOR_STATIC) {
			pDC->SetBkColor(Window());
			pDC->SetTextColor(Text());
			return WindowBrush();
		}
		return defaultBrush;
	}

	void DrawDialerKey(CDC* pDC, const CRect& rect, bool pressed, bool hot, int dpi)
	{
		COLORREF face = Surface();
		COLORREF border = Border();
		if (pressed) {
			face = SurfacePressed();
			border = Accent();
		}
		else if (hot) {
			face = SurfaceHover();
			border = Accent();
		}
		CBrush brush(face);
		CPen pen(PS_SOLID, 1, border);
		CPen* oldPen = pDC->SelectObject(&pen);
		CBrush* oldBrush = pDC->SelectObject(&brush);
		CRect rr = rect;
		rr.DeflateRect(1, 1);
		int radius = MulDiv(7, dpi, 96);
		pDC->RoundRect(rr, CPoint(radius, radius));
		pDC->SelectObject(oldBrush);
		pDC->SelectObject(oldPen);
		pDC->SetTextColor(Text());
	}
}
