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

	// Aplica as cores do tema em WM_CTLCOLOR (fundo de dialogos e textos estaticos).
	HBRUSH CtlColor(CDC* pDC, UINT nCtlColor, HBRUSH defaultBrush);

	// Desenha o fundo de uma tecla do discador (CButtonDialer) e define a cor
	// do texto no DC.
	void DrawDialerKey(CDC* pDC, const CRect& rect, bool pressed, bool hot, int dpi);
}
