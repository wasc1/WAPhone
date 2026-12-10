#include "stdafx.h"
#include "resource.h"
#include "wap/WAPhoneTheme.h"
#include "wap/WAPhoneSettings.h"

#include <uxtheme.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "uxtheme.lib")

namespace
{
	bool g_dark = false;

	CBrush g_windowBrush;
	COLORREF g_windowBrushColor = CLR_INVALID;
	CBrush g_surfaceBrush;
	COLORREF g_surfaceBrushColor = CLR_INVALID;

	const TCHAR* kHotProp = _T("WAPhoneHot");
	const TCHAR* kColorProp = _T("WAPhoneColor");
	const TCHAR* kCheckedGlyphProp = _T("WAPhoneCheckedGlyph");

	// Icones: Segoe Fluent Icons (Windows 11) ou Segoe MDL2 Assets (Windows 10).
	const WCHAR kGlyphPhone = 0xE717;
	const WCHAR kGlyphHangUp = 0xE778;
	const WCHAR kGlyphRedial = 0xE72C;
	const WCHAR kGlyphClear = 0xE894;
	const WCHAR kGlyphBackspace = 0xE750;

	enum FontFace
	{
		FaceText = 0,
		FaceIcons = 1
	};

	struct FontEntry
	{
		int face;
		int px;
		int weight;
		HFONT font;
	};

	FontEntry g_fonts[32];
	int g_fontCount = 0;

	int Scale(int value, int dpi)
	{
		return MulDiv(value, dpi, 96);
	}

	int DpiOf(HDC hdc)
	{
		int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
		return dpi > 0 ? dpi : 96;
	}

	COLORREF Mix(COLORREF a, COLORREF b, int percentB)
	{
		int pa = 100 - percentB;
		return RGB(
			(GetRValue(a) * pa + GetRValue(b) * percentB) / 100,
			(GetGValue(a) * pa + GetGValue(b) * percentB) / 100,
			(GetBValue(a) * pa + GetBValue(b) * percentB) / 100);
	}

	int CALLBACK FontExistsProc(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM lParam)
	{
		*(bool*)lParam = true;
		return 0;
	}

	bool FontExists(LPCWSTR face)
	{
		LOGFONTW lf = {};
		lf.lfCharSet = DEFAULT_CHARSET;
		wcscpy_s(lf.lfFaceName, face);
		bool found = false;
		HDC hdc = ::GetDC(NULL);
		EnumFontFamiliesExW(hdc, &lf, FontExistsProc, (LPARAM)&found, 0);
		::ReleaseDC(NULL, hdc);
		return found;
	}

	LPCWSTR IconFace()
	{
		static int state = 0;
		if (state == 0) {
			state = FontExists(L"Segoe Fluent Icons") ? 1 : 2;
		}
		return state == 1 ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
	}

	HFONT GetFont(int face, int px, int weight)
	{
		for (int i = 0; i < g_fontCount; i++) {
			if (g_fonts[i].face == face && g_fonts[i].px == px && g_fonts[i].weight == weight) {
				return g_fonts[i].font;
			}
		}
		LOGFONTW lf = {};
		lf.lfHeight = -px;
		lf.lfWeight = weight;
		lf.lfCharSet = DEFAULT_CHARSET;
		lf.lfQuality = CLEARTYPE_QUALITY;
		wcscpy_s(lf.lfFaceName, face == FaceIcons ? IconFace() : L"Segoe UI");
		HFONT font = CreateFontIndirectW(&lf);
		if (g_fontCount == _countof(g_fonts)) {
			DeleteObject(g_fonts[0].font);
			memmove(&g_fonts[0], &g_fonts[1], sizeof(FontEntry) * (_countof(g_fonts) - 1));
			g_fontCount--;
		}
		FontEntry entry = { face, px, weight, font };
		g_fonts[g_fontCount++] = entry;
		return font;
	}

	// Variante de uma fonte existente com outro peso (abas, por exemplo).
	HFONT GetFontLike(HFONT base, int weight, int dpi)
	{
		LOGFONT lf = {};
		if (!base || !GetObject(base, sizeof(lf), &lf)) {
			return GetFont(FaceText, Scale(13, dpi), weight);
		}
		int px = lf.lfHeight < 0 ? -lf.lfHeight : lf.lfHeight;
		return GetFont(FaceText, px, weight);
	}

	void EnsureGdiplus()
	{
		static ULONG_PTR token = 0;
		if (!token) {
			Gdiplus::GdiplusStartupInput input;
			Gdiplus::GdiplusStartup(&token, &input, NULL);
		}
	}

	Gdiplus::Color ToColor(COLORREF c)
	{
		return Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c));
	}

	void AddRoundRect(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& r, float radius)
	{
		float d = radius * 2;
		if (d > r.Width) {
			d = r.Width;
		}
		if (d > r.Height) {
			d = r.Height;
		}
		if (d < 1) {
			path.AddRectangle(r);
			return;
		}
		path.AddArc(r.X, r.Y, d, d, 180, 90);
		path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
		path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
		path.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
		path.CloseFigure();
	}

	// Retangulo arredondado com anti-aliasing. border = CLR_INVALID para sem borda.
	void FillRound(HDC hdc, const CRect& rc, float radius, COLORREF fill, COLORREF border = CLR_INVALID)
	{
		if (rc.IsRectEmpty()) {
			return;
		}
		EnsureGdiplus();
		Gdiplus::Graphics g(hdc);
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		Gdiplus::RectF r((float)rc.left, (float)rc.top, (float)rc.Width(), (float)rc.Height());
		if (border != CLR_INVALID) {
			r.X += 0.5f;
			r.Y += 0.5f;
			r.Width -= 1;
			r.Height -= 1;
		}
		Gdiplus::GraphicsPath path;
		AddRoundRect(path, r, radius);
		if (fill != CLR_INVALID) {
			Gdiplus::SolidBrush brush(ToColor(fill));
			g.FillPath(&brush, &path);
		}
		if (border != CLR_INVALID) {
			Gdiplus::Pen pen(ToColor(border), 1.0f);
			g.DrawPath(&pen, &path);
		}
	}

	// Desenho sem cintilacao: tudo vai para um bitmap e depois e copiado.
	class Buffer
	{
	public:
		Buffer(HDC target, const CRect& rect)
			: m_target(target), m_rect(rect)
		{
			m_dc = CreateCompatibleDC(target);
			m_bitmap = CreateCompatibleBitmap(target, rect.Width() > 0 ? rect.Width() : 1, rect.Height() > 0 ? rect.Height() : 1);
			m_old = SelectObject(m_dc, m_bitmap);
			SetBkMode(m_dc, TRANSPARENT);
		}
		~Buffer()
		{
			BitBlt(m_target, m_rect.left, m_rect.top, m_rect.Width(), m_rect.Height(), m_dc, 0, 0, SRCCOPY);
			SelectObject(m_dc, m_old);
			DeleteObject(m_bitmap);
			DeleteDC(m_dc);
		}
		HDC dc() const { return m_dc; }
		CRect local() const { return CRect(0, 0, m_rect.Width(), m_rect.Height()); }
	private:
		HDC m_target;
		CRect m_rect;
		HDC m_dc;
		HBITMAP m_bitmap;
		HGDIOBJ m_old;
	};

	void FillSolid(HDC hdc, const CRect& rc, COLORREF color)
	{
		COLORREF old = SetBkColor(hdc, color);
		ExtTextOut(hdc, 0, 0, ETO_OPAQUE, &rc, NULL, 0, NULL);
		SetBkColor(hdc, old);
	}

	void DrawGlyph(HDC hdc, WCHAR glyph, const CRect& rc, int px, COLORREF color)
	{
		HGDIOBJ old = SelectObject(hdc, GetFont(FaceIcons, px, FW_NORMAL));
		SetTextColor(hdc, color);
		CRect r = rc;
		DrawTextW(hdc, &glyph, 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		SelectObject(hdc, old);
	}

	int TextWidth(HDC hdc, const CString& text)
	{
		CRect r(0, 0, 0, 0);
		DrawText(hdc, text, -1, &r, DT_CALCRECT | DT_SINGLELINE | DT_HIDEPREFIX);
		return r.Width();
	}

	bool IsHot(HWND hwnd)
	{
		return GetProp(hwnd, kHotProp) != NULL;
	}

	void TrackHot(HWND hwnd, bool hot)
	{
		if (hot == IsHot(hwnd)) {
			return;
		}
		if (hot) {
			SetProp(hwnd, kHotProp, (HANDLE)1);
			TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
			TrackMouseEvent(&tme);
		}
		else {
			RemoveProp(hwnd, kHotProp);
		}
		InvalidateRect(hwnd, NULL, FALSE);
	}

	// ------------------------------------------------------------------
	// Barra de abas

	int g_hotTab = -1;

	// Nao pinta sobre controles irmaos que ficam em cima da barra (botao de menu).
	void ExcludeSiblings(HWND hwnd, HDC hdc)
	{
		CRect self;
		::GetWindowRect(hwnd, &self);
		for (HWND sibling = ::GetWindow(hwnd, GW_HWNDFIRST); sibling; sibling = ::GetWindow(sibling, GW_HWNDNEXT)) {
			if (sibling == hwnd || !::IsWindowVisible(sibling)) {
				continue;
			}
			CRect rect;
			::GetWindowRect(sibling, &rect);
			CRect overlap;
			if (overlap.IntersectRect(&rect, &self)) {
				overlap.OffsetRect(-self.left, -self.top);
				ExcludeClipRect(hdc, overlap.left, overlap.top, overlap.right, overlap.bottom);
			}
		}
	}

	void PaintTabs(HWND hwnd, HDC target)
	{
		ExcludeSiblings(hwnd, target);
		CRect client;
		::GetClientRect(hwnd, &client);
		Buffer buffer(target, client);
		HDC hdc = buffer.dc();
		int dpi = DpiOf(target);

		FillSolid(hdc, client, WAPhoneTheme::Window());
		FillSolid(hdc, CRect(0, client.bottom - 1, client.right, client.bottom), WAPhoneTheme::Border());

		HFONT base = (HFONT)::SendMessage(hwnd, WM_GETFONT, 0, 0);
		HFONT regular = GetFontLike(base, FW_NORMAL, dpi);
		HFONT bold = GetFontLike(base, FW_SEMIBOLD, dpi);
		int count = TabCtrl_GetItemCount(hwnd);
		int sel = TabCtrl_GetCurSel(hwnd);
		int line = Scale(3, dpi);

		for (int i = 0; i < count; i++) {
			CRect item;
			if (!TabCtrl_GetItemRect(hwnd, i, &item)) {
				continue;
			}
			TCHAR text[128] = {};
			TCITEM tci = {};
			tci.mask = TCIF_TEXT;
			tci.pszText = text;
			tci.cchTextMax = _countof(text);
			TabCtrl_GetItem(hwnd, i, &tci);

			bool selected = i == sel;
			HGDIOBJ old = SelectObject(hdc, selected ? bold : regular);
			SetTextColor(hdc, selected || i == g_hotTab ? WAPhoneTheme::Text() : WAPhoneTheme::MutedText());
			CRect textRect(item.left, 0, item.right, client.bottom - line);
			DrawText(hdc, text, -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
			if (selected) {
				int width = TextWidth(hdc, text) + Scale(12, dpi);
				if (width > item.Width()) {
					width = item.Width();
				}
				int left = item.left + (item.Width() - width) / 2;
				FillRound(hdc, CRect(left, client.bottom - line, left + width, client.bottom), line / 2.0f, WAPhoneTheme::Accent());
			}
			SelectObject(hdc, old);
		}
	}

	LRESULT CALLBACK TabProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
	{
		switch (msg) {
		case WM_PAINT: {
			// O sublinhado fica fora da area que o controle invalida.
			InvalidateRect(hwnd, NULL, FALSE);
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);
			PaintTabs(hwnd, hdc);
			EndPaint(hwnd, &ps);
			return 0;
		}
		case WM_PRINTCLIENT:
			PaintTabs(hwnd, (HDC)wParam);
			return 0;
		case WM_ERASEBKGND:
			return 1;
		case WM_MOUSEMOVE: {
			TCHITTESTINFO hit = {};
			hit.pt.x = GET_X_LPARAM(lParam);
			hit.pt.y = GET_Y_LPARAM(lParam);
			int index = TabCtrl_HitTest(hwnd, &hit);
			if (index != g_hotTab) {
				g_hotTab = index;
				InvalidateRect(hwnd, NULL, FALSE);
			}
			TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
			TrackMouseEvent(&tme);
			break;
		}
		case WM_MOUSELEAVE:
			g_hotTab = -1;
			InvalidateRect(hwnd, NULL, FALSE);
			break;
		case TCM_SETCURSEL:
		case TCM_SETITEM:
		case TCM_INSERTITEM:
		case TCM_DELETEITEM: {
			LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
			InvalidateRect(hwnd, NULL, FALSE);
			return result;
		}
		case WM_NCDESTROY:
			RemoveWindowSubclass(hwnd, TabProc, id);
			break;
		}
		return DefSubclassProc(hwnd, msg, wParam, lParam);
	}

	// ------------------------------------------------------------------
	// Botoes de icone (video, mensagem, mudo, espera, menu)

	void PaintIconButton(HWND hwnd, HDC target, WCHAR glyph)
	{
		CRect client;
		::GetClientRect(hwnd, &client);
		Buffer buffer(target, client);
		HDC hdc = buffer.dc();
		int dpi = DpiOf(target);

		FillSolid(hdc, client, WAPhoneTheme::Window());

		bool enabled = ::IsWindowEnabled(hwnd) != FALSE;
		LRESULT state = ::SendMessage(hwnd, BM_GETSTATE, 0, 0);
		bool pressed = (state & BST_PUSHED) != 0;
		bool checked = (state & BST_CHECKED) != 0;
		bool hot = IsHot(hwnd);
		HANDLE colorProp = GetProp(hwnd, kColorProp);
		COLORREF custom = colorProp ? (COLORREF)((UINT_PTR)colorProp - 1) : CLR_INVALID;
		if (checked && GetProp(hwnd, kCheckedGlyphProp)) {
			glyph = (WCHAR)(UINT_PTR)GetProp(hwnd, kCheckedGlyphProp);
		}

		CRect shape = client;
		shape.DeflateRect(Scale(2, dpi), Scale(2, dpi));
		int side = shape.Width() < shape.Height() ? shape.Width() : shape.Height();
		float radius = side / 2.0f;
		COLORREF fill = WAPhoneTheme::Surface();
		COLORREF edge = WAPhoneTheme::Border();
		if (!enabled) {
			fill = WAPhoneTheme::DisabledSurface();
		}
		else if (checked) {
			COLORREF tint = custom != CLR_INVALID ? custom : WAPhoneTheme::Accent();
			fill = Mix(WAPhoneTheme::Surface(), tint, WAPhoneTheme::IsDark() ? 30 : 15);
			edge = Mix(WAPhoneTheme::Border(), tint, 50);
		}
		else if (pressed) {
			fill = WAPhoneTheme::SurfacePressed();
		}
		else if (hot) {
			fill = WAPhoneTheme::SurfaceHover();
			edge = Mix(WAPhoneTheme::Border(), WAPhoneTheme::Accent(), 35);
		}
		FillRound(hdc, shape, radius, fill, edge);

		if (glyph) {
			int px = shape.Height() * 50 / 100;
			if (px > Scale(18, dpi)) {
				px = Scale(18, dpi);
			}
			COLORREF color = !enabled ? WAPhoneTheme::DisabledText() : (custom != CLR_INVALID ? custom : (checked ? WAPhoneTheme::Accent() : WAPhoneTheme::Text()));
			DrawGlyph(hdc, glyph, client, px, color);
		}
		else {
			HICON icon = (HICON)::SendMessage(hwnd, BM_GETIMAGE, IMAGE_ICON, 0);
			if (icon) {
				int size = Scale(16, dpi);
				int x = (client.Width() - size) / 2;
				int y = (client.Height() - size) / 2;
				if (enabled) {
					DrawIconEx(hdc, x, y, icon, size, size, 0, NULL, DI_NORMAL);
				}
				else {
					DrawState(hdc, NULL, NULL, (LPARAM)icon, 0, x, y, size, size, DST_ICON | DSS_DISABLED);
				}
			}
		}
	}

	LRESULT CALLBACK IconButtonProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR ref)
	{
		WCHAR glyph = (WCHAR)ref;
		switch (msg) {
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);
			PaintIconButton(hwnd, hdc, glyph);
			EndPaint(hwnd, &ps);
			return 0;
		}
		case WM_PRINTCLIENT:
			PaintIconButton(hwnd, (HDC)wParam, glyph);
			return 0;
		case WM_ERASEBKGND:
			return 1;
		case WM_MOUSEMOVE:
			TrackHot(hwnd, true);
			break;
		case WM_MOUSELEAVE:
			TrackHot(hwnd, false);
			break;
		// O botao nativo desenha direto nessas mensagens; redesenha por cima.
		case BM_SETSTATE:
		case BM_SETCHECK:
		case BM_SETIMAGE:
		case WM_ENABLE:
		case WM_SETFOCUS:
		case WM_KILLFOCUS:
		case WM_SETTEXT:
		case WM_LBUTTONDOWN:
		case WM_LBUTTONDBLCLK:
		case WM_LBUTTONUP:
		case WM_CAPTURECHANGED:
		case WM_KEYDOWN:
		case WM_KEYUP:
		case WM_UPDATEUISTATE: {
			LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
			if (::IsWindow(hwnd)) {
				RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
			}
			return result;
		}
		case WM_NCDESTROY:
			RemoveProp(hwnd, kHotProp);
			RemoveProp(hwnd, kColorProp);
			RemoveProp(hwnd, kCheckedGlyphProp);
			RemoveWindowSubclass(hwnd, IconButtonProc, id);
			break;
		}
		return DefSubclassProc(hwnd, msg, wParam, lParam);
	}

	// ------------------------------------------------------------------
	// Listas, campos e combobox

	LRESULT CALLBACK ListProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR)
	{
		if (msg == WM_NOTIFY) {
			NMHDR* hdr = (NMHDR*)lParam;
			if (hdr->code == NM_CUSTOMDRAW && hdr->hwndFrom == ListView_GetHeader(hwnd)) {
				NMCUSTOMDRAW* cd = (NMCUSTOMDRAW*)lParam;
				if (cd->dwDrawStage == CDDS_PREPAINT) {
					return CDRF_NOTIFYITEMDRAW;
				}
				if (cd->dwDrawStage == CDDS_ITEMPREPAINT) {
					SetTextColor(cd->hdc, WAPhoneTheme::MutedText());
					return CDRF_DODEFAULT;
				}
			}
		}
		else if (msg == WM_NCDESTROY) {
			RemoveWindowSubclass(hwnd, ListProc, id);
		}
		return DefSubclassProc(hwnd, msg, wParam, lParam);
	}

	bool HasFocusWithin(HWND hwnd)
	{
		HWND focus = ::GetFocus();
		return focus && (focus == hwnd || ::IsChild(hwnd, focus));
	}

	void DrawFrame(HWND hwnd, HDC hdc, const CRect& rect)
	{
		COLORREF color = HasFocusWithin(hwnd) ? WAPhoneTheme::Accent() : WAPhoneTheme::Border();
		HBRUSH brush = CreateSolidBrush(color);
		FrameRect(hdc, &rect, brush);
		DeleteObject(brush);
	}

	// Borda de 1px nas cores do tema para campos de texto e combobox.
	LRESULT CALLBACK FrameProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR ref)
	{
		bool combo = ref != 0;
		switch (msg) {
		case WM_NCPAINT:
			if (!combo) {
				LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
				if (GetWindowLong(hwnd, GWL_STYLE) & WS_BORDER || GetWindowLong(hwnd, GWL_EXSTYLE) & WS_EX_CLIENTEDGE) {
					HDC hdc = GetWindowDC(hwnd);
					CRect rect;
					::GetWindowRect(hwnd, &rect);
					rect.OffsetRect(-rect.left, -rect.top);
					DrawFrame(hwnd, hdc, rect);
					if (GetWindowLong(hwnd, GWL_EXSTYLE) & WS_EX_CLIENTEDGE) {
						rect.DeflateRect(1, 1);
						HBRUSH brush = CreateSolidBrush(WAPhoneTheme::Surface());
						FrameRect(hdc, &rect, brush);
						DeleteObject(brush);
					}
					::ReleaseDC(hwnd, hdc);
				}
				return result;
			}
			break;
		case WM_PAINT:
			if (combo) {
				LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
				HDC hdc = ::GetDC(hwnd);
				CRect rect;
				::GetClientRect(hwnd, &rect);
				DrawFrame(hwnd, hdc, rect);
				::ReleaseDC(hwnd, hdc);
				return result;
			}
			break;
		case WM_SETFOCUS:
		case WM_KILLFOCUS:
		case WM_COMMAND: {
			LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
			if (combo) {
				InvalidateRect(hwnd, NULL, FALSE);
			}
			else {
				SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
			}
			return result;
		}
		case WM_NCDESTROY:
			RemoveWindowSubclass(hwnd, FrameProc, id);
			break;
		}
		return DefSubclassProc(hwnd, msg, wParam, lParam);
	}

	BOOL CALLBACK ApplyChildProc(HWND hwnd, LPARAM lParam)
	{
		bool dark = lParam != 0;
		WCHAR cls[32] = {};
		GetClassNameW(hwnd, cls, _countof(cls));
		if (wcscmp(cls, WC_LISTVIEWW) == 0) {
			ListView_SetBkColor(hwnd, WAPhoneTheme::Window());
			ListView_SetTextBkColor(hwnd, WAPhoneTheme::Window());
			ListView_SetTextColor(hwnd, WAPhoneTheme::Text());
			SetWindowTheme(hwnd, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
			HWND header = ListView_GetHeader(hwnd);
			if (header) {
				SetWindowTheme(header, dark ? L"DarkMode_ItemsView" : L"ItemsView", NULL);
			}
			SetWindowSubclass(hwnd, ListProc, 1, 0);
		}
		else if (wcscmp(cls, WC_COMBOBOXW) == 0) {
			SetWindowTheme(hwnd, dark ? L"DarkMode_CFD" : L"CFD", NULL);
			SetWindowSubclass(hwnd, FrameProc, 1, 1);
		}
		else if (wcscmp(cls, WC_EDITW) == 0) {
			WCHAR parentCls[32] = {};
			GetClassNameW(::GetParent(hwnd), parentCls, _countof(parentCls));
			if (wcscmp(parentCls, WC_COMBOBOXW) != 0) {
				SetWindowTheme(hwnd, dark ? L"DarkMode_CFD" : L"CFD", NULL);
				SetWindowSubclass(hwnd, FrameProc, 1, 0);
				SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
			}
		}
		return TRUE;
	}
}

namespace WAPhoneTheme
{
	bool IsDark()
	{
		return g_dark;
	}

	bool SystemIsDark()
	{
		DWORD value = 1;
		DWORD size = sizeof(value);
		RegGetValueW(HKEY_CURRENT_USER,
			L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
			L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &value, &size);
		return value == 0;
	}

	BOOL ResolveDark(BOOL systemDark)
	{
		int mode = WAPhoneSettings::ThemeMode();
		g_dark = mode == ModeDark || (mode == ModeSystem && systemDark);
		return g_dark ? TRUE : FALSE;
	}

	void Refresh()
	{
		ResolveDark(SystemIsDark() ? TRUE : FALSE);
	}

	// Paleta da marca WAP (wapconsultoria.tec.br): azul-marinho #1C3D57,
	// azul #245DFF, verde #18A66A.
	COLORREF Window() { return g_dark ? RGB(11, 23, 36) : RGB(247, 250, 252); }
	COLORREF Surface() { return g_dark ? RGB(18, 43, 70) : RGB(255, 255, 255); }
	COLORREF SurfaceHover() { return g_dark ? RGB(26, 56, 90) : RGB(234, 244, 255); }
	COLORREF SurfacePressed() { return g_dark ? RGB(33, 70, 115) : RGB(213, 230, 251); }
	COLORREF Border() { return g_dark ? RGB(36, 64, 95) : RGB(219, 229, 239); }
	COLORREF Text() { return g_dark ? RGB(245, 251, 255) : RGB(28, 61, 87); }
	COLORREF MutedText() { return g_dark ? RGB(143, 163, 184) : RGB(100, 116, 135); }
	COLORREF Accent() { return g_dark ? RGB(77, 127, 255) : RGB(36, 93, 255); }
	COLORREF AccentHover() { return g_dark ? RGB(122, 159, 255) : RGB(7, 87, 200); }
	COLORREF AccentText() { return RGB(255, 255, 255); }
	COLORREF DisabledSurface() { return g_dark ? RGB(20, 37, 56) : RGB(230, 237, 244); }
	COLORREF DisabledText() { return g_dark ? RGB(79, 102, 128) : RGB(160, 174, 189); }
	COLORREF Success() { return g_dark ? RGB(34, 181, 115) : RGB(24, 166, 106); }
	COLORREF Danger() { return g_dark ? RGB(240, 96, 93) : RGB(229, 72, 77); }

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

	HBRUSH SurfaceBrush()
	{
		COLORREF color = Surface();
		if (!g_surfaceBrush.GetSafeHandle() || g_surfaceBrushColor != color) {
			if (g_surfaceBrush.GetSafeHandle()) {
				g_surfaceBrush.DeleteObject();
			}
			g_surfaceBrush.CreateSolidBrush(color);
			g_surfaceBrushColor = color;
		}
		return (HBRUSH)g_surfaceBrush.GetSafeHandle();
	}

	HBRUSH CtlColor(CDC* pDC, UINT nCtlColor, HBRUSH defaultBrush)
	{
		switch (nCtlColor) {
		case CTLCOLOR_DLG:
		case CTLCOLOR_STATIC:
		case CTLCOLOR_BTN:
			pDC->SetBkColor(Window());
			pDC->SetTextColor(Text());
			return WindowBrush();
		case CTLCOLOR_EDIT:
		case CTLCOLOR_LISTBOX:
			pDC->SetBkColor(Surface());
			pDC->SetTextColor(Text());
			return SurfaceBrush();
		}
		return defaultBrush;
	}

	void DrawDialerKey(LPDRAWITEMSTRUCT lpDIS, const CString& text, const CString& letters, bool forceNumeric, bool hot, int dpi)
	{
		Buffer buffer(lpDIS->hDC, lpDIS->rcItem);
		HDC hdc = buffer.dc();
		CRect r = buffer.local();
		bool pressed = (lpDIS->itemState & ODS_SELECTED) != 0;
		bool disabled = (lpDIS->itemState & ODS_DISABLED) != 0;

		FillSolid(hdc, r, Window());
		CRect key = r;
		key.DeflateRect(Scale(3, dpi), Scale(3, dpi));
		COLORREF face = disabled ? DisabledSurface() : (pressed ? SurfacePressed() : (hot ? SurfaceHover() : Surface()));
		COLORREF edge = !disabled && (pressed || hot) ? Mix(Border(), Accent(), 35) : Border();
		FillRound(hdc, key, (float)Scale(12, dpi), face, edge);

		WCHAR glyph = 0;
		if (!forceNumeric) {
			if (text == _T("R")) {
				glyph = kGlyphRedial;
			}
			else if (text == _T("C")) {
				glyph = kGlyphClear;
			}
			else if (text == _T("<")) {
				glyph = kGlyphBackspace;
			}
		}
		bool secondary = glyph != 0 || text == _T("+");
		COLORREF color = disabled ? DisabledText() : (secondary ? MutedText() : Text());

		if (glyph) {
			int px = r.Height() * 40 / 100;
			if (px > Scale(17, dpi)) {
				px = Scale(17, dpi);
			}
			DrawGlyph(hdc, glyph, r, px, color);
			return;
		}

		int digitPx = r.Height() * 48 / 100;
		if (digitPx > Scale(26, dpi)) {
			digitPx = Scale(26, dpi);
		}
		if (secondary && digitPx > Scale(20, dpi)) {
			digitPx = Scale(20, dpi);
		}
		// Posicao pela linha de base: altura visivel ~70% do tamanho da fonte.
		int letterPx = Scale(9, dpi);
		int digitCap = digitPx * 70 / 100;
		int letterCap = letterPx * 72 / 100;
		int gap = Scale(5, dpi);
		int block = digitCap + gap + letterCap;
		bool roomForLetters = !forceNumeric && !secondary && r.Height() >= block + Scale(6, dpi);
		int centerX = r.Width() / 2;
		int baseline = roomForLetters ? (r.Height() - block) / 2 + digitCap : (r.Height() + digitCap) / 2;

		UINT oldAlign = SetTextAlign(hdc, TA_BASELINE | TA_CENTER);
		HGDIOBJ old = SelectObject(hdc, GetFont(FaceText, digitPx, secondary ? FW_NORMAL : FW_LIGHT));
		SetTextColor(hdc, color);
		TextOut(hdc, centerX, baseline, text, text.GetLength());

		if (roomForLetters && !letters.IsEmpty()) {
			SelectObject(hdc, GetFont(FaceText, letterPx, FW_SEMIBOLD));
			SetTextColor(hdc, disabled ? DisabledText() : MutedText());
			int oldExtra = SetTextCharacterExtra(hdc, Scale(1, dpi));
			TextOut(hdc, centerX, baseline + gap + letterCap, letters, letters.GetLength());
			SetTextCharacterExtra(hdc, oldExtra);
		}
		SelectObject(hdc, old);
		SetTextAlign(hdc, oldAlign);
	}

	void DrawActionButton(CWnd* button, LPDRAWITEMSTRUCT lpDIS, bool hot)
	{
		Buffer buffer(lpDIS->hDC, lpDIS->rcItem);
		HDC hdc = buffer.dc();
		CRect r = buffer.local();
		int dpi = DpiOf(lpDIS->hDC);
		bool pressed = (lpDIS->itemState & ODS_SELECTED) != 0;
		bool disabled = (lpDIS->itemState & ODS_DISABLED) != 0;
		bool end = button->GetDlgCtrlID() == IDC_END;

		FillSolid(hdc, r, Window());

		COLORREF face = end ? Danger() : Success();
		if (disabled) {
			face = DisabledSurface();
		}
		else if (pressed) {
			face = Mix(face, RGB(0, 0, 0), 15);
		}
		else if (hot) {
			face = Mix(face, RGB(255, 255, 255), 12);
		}
		CRect pill = r;
		pill.DeflateRect(Scale(2, dpi), Scale(2, dpi));
		FillRound(hdc, pill, pill.Height() / 2.0f, face);

		COLORREF fg = disabled ? DisabledText() : RGB(255, 255, 255);
		CString caption;
		button->GetWindowText(caption);
		HFONT font = (HFONT)button->SendMessage(WM_GETFONT);
		HGDIOBJ textFont = font ? (HGDIOBJ)font : (HGDIOBJ)GetFont(FaceText, Scale(14, dpi), FW_SEMIBOLD);
		HGDIOBJ old = SelectObject(hdc, textFont);
		int textWidth = TextWidth(hdc, caption);
		int glyphPx = Scale(16, dpi);
		int gap = Scale(8, dpi);
		WCHAR glyph = end ? kGlyphHangUp : kGlyphPhone;
		int total = glyphPx + gap + textWidth;

		if (caption.IsEmpty() || total > pill.Width() - Scale(16, dpi)) {
			DrawGlyph(hdc, glyph, r, glyphPx, fg);
		}
		else {
			int x = (r.Width() - total) / 2;
			DrawGlyph(hdc, glyph, CRect(x, r.top, x + glyphPx, r.bottom), glyphPx, fg);
			SelectObject(hdc, textFont);
			SetTextColor(hdc, fg);
			CRect textRect(x + glyphPx + gap, r.top, r.right, r.bottom);
			DrawText(hdc, caption, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_HIDEPREFIX);
		}
		SelectObject(hdc, old);
	}

	void DrawChipButton(CWnd* button, LPDRAWITEMSTRUCT lpDIS, bool checked, bool hot, bool pushed)
	{
		Buffer buffer(lpDIS->hDC, lpDIS->rcItem);
		HDC hdc = buffer.dc();
		CRect r = buffer.local();
		int dpi = DpiOf(lpDIS->hDC);
		bool disabled = (lpDIS->itemState & ODS_DISABLED) != 0;
		pushed = pushed || (lpDIS->itemState & ODS_SELECTED) != 0;

		FillSolid(hdc, r, Window());

		COLORREF fill;
		COLORREF border = CLR_INVALID;
		COLORREF fg;
		if (disabled) {
			fill = Window();
			border = Border();
			fg = DisabledText();
		}
		else if (checked) {
			fill = pushed ? Mix(Accent(), RGB(0, 0, 0), 15) : (hot ? AccentHover() : Accent());
			fg = AccentText();
		}
		else {
			fill = pushed ? SurfacePressed() : (hot ? SurfaceHover() : Window());
			border = Border();
			fg = hot ? Text() : MutedText();
		}
		CRect chip = r;
		chip.DeflateRect(Scale(2, dpi), Scale(1, dpi));
		FillRound(hdc, chip, chip.Height() / 2.0f, fill, border);

		CString caption;
		button->GetWindowText(caption);
		int px = chip.Height() * 55 / 100;
		if (px > Scale(11, dpi)) {
			px = Scale(11, dpi);
		}
		HGDIOBJ old = SelectObject(hdc, GetFont(FaceText, px, FW_SEMIBOLD));
		SetTextColor(hdc, fg);
		DrawText(hdc, caption, -1, &chip, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_HIDEPREFIX | DT_END_ELLIPSIS);
		SelectObject(hdc, old);
	}

	bool DrawSlider(CSliderCtrl* slider, NMCUSTOMDRAW* nmcd, LRESULT* result, bool active)
	{
		if (slider->GetStyle() & TBS_VERT) {
			return false;
		}
		switch (nmcd->dwDrawStage) {
		case CDDS_PREPAINT:
			*result = CDRF_NOTIFYITEMDRAW;
			return true;
		case CDDS_ITEMPREPAINT:
			break;
		default:
			*result = CDRF_DODEFAULT;
			return true;
		}

		HDC hdc = nmcd->hdc;
		int dpi = DpiOf(hdc);
		CRect channel;
		slider->GetChannelRect(&channel);
		if (channel.bottom > channel.right) {
			std::swap(channel.left, channel.top);
			std::swap(channel.right, channel.bottom);
		}
		CRect thumb;
		slider->GetThumbRect(&thumb);
		int cy = (channel.top + channel.bottom) / 2;
		int height = Scale(4, dpi);
		CRect track(channel.left + Scale(2, dpi), cy - height / 2, channel.right - Scale(2, dpi), cy - height / 2 + height);

		switch (nmcd->dwItemSpec) {
		case TBCD_TICS:
			*result = CDRF_SKIPDEFAULT;
			return true;
		case TBCD_CHANNEL: {
			FillRound(hdc, track, height / 2.0f, active ? Border() : DisabledSurface());
			int thumbX = (thumb.left + thumb.right) / 2;
			if (thumbX > track.left) {
				CRect value(track.left, track.top, thumbX < track.right ? thumbX : track.right, track.bottom);
				FillRound(hdc, value, height / 2.0f, Mix(Window(), Accent(), active ? 45 : 25));
			}
			int min, max, selMin, selMax;
			slider->GetRange(min, max);
			slider->GetSelection(selMin, selMax);
			if (active && max > min && selMax > selMin) {
				bool clipping = selMax >= max;
				int x0 = track.left + MulDiv(selMin - min, track.Width(), max - min);
				int x1 = track.left + MulDiv(selMax - min, track.Width(), max - min);
				FillRound(hdc, CRect(x0, track.top, x1, track.bottom), height / 2.0f, clipping ? Danger() : Accent());
			}
			*result = CDRF_SKIPDEFAULT;
			return true;
		}
		case TBCD_THUMB: {
			int d = thumb.Width() < thumb.Height() ? thumb.Width() : thumb.Height();
			if (d > Scale(16, dpi)) {
				d = Scale(16, dpi);
			}
			int cx = (thumb.left + thumb.right) / 2;
			CRect knob(cx - d / 2, cy - d / 2, cx - d / 2 + d, cy - d / 2 + d);
			bool hot = (nmcd->uItemState & (CDIS_HOT | CDIS_SELECTED)) != 0;
			COLORREF color = !active ? MutedText() : (hot ? AccentHover() : Accent());
			FillRound(hdc, knob, d / 2.0f, color);
			CRect dot = knob;
			dot.DeflateRect(d / 3, d / 3);
			FillRound(hdc, dot, dot.Width() / 2.0f, Window());
			*result = CDRF_SKIPDEFAULT;
			return true;
		}
		}
		*result = CDRF_DODEFAULT;
		return true;
	}

	void DrawStatusBackground(CDC* pDC, const CRect& rect)
	{
		pDC->FillSolidRect(rect, Window());
		pDC->FillSolidRect(rect.left, rect.top, rect.Width(), 1, Border());
	}

	COLORREF StatusText()
	{
		return Text();
	}

	void AttachTabControl(HWND tab)
	{
		if (tab) {
			SetWindowSubclass(tab, TabProc, 1, 0);
			InvalidateRect(tab, NULL, TRUE);
		}
	}

	void AttachIconButton(HWND button, WCHAR glyph, COLORREF color, WCHAR checkedGlyph)
	{
		if (button) {
			if (color != CLR_INVALID) {
				SetProp(button, kColorProp, (HANDLE)(UINT_PTR)(color + 1));
			}
			if (checkedGlyph) {
				SetProp(button, kCheckedGlyphProp, (HANDLE)(UINT_PTR)checkedGlyph);
			}
			SetWindowTheme(button, L"", L"");
			SetWindowSubclass(button, IconButtonProc, 1, (DWORD_PTR)glyph);
			InvalidateRect(button, NULL, TRUE);
		}
	}

	void ApplyToChildren(HWND parent)
	{
		EnumChildWindows(parent, ApplyChildProc, g_dark ? 1 : 0);
		RedrawWindow(parent, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
	}

	COLORREF Star() { return RGB(250, 190, 20); }
	COLORREF Warning() { return g_dark ? RGB(255, 176, 64) : RGB(255, 159, 28); }

	COLORREF Blend(COLORREF a, COLORREF b, int percentB)
	{
		return Mix(a, b, percentB);
	}

	HFONT Font(int px, int weight)
	{
		return GetFont(FaceText, px, weight);
	}

	void Rounded(HDC hdc, const CRect& rect, float radius, COLORREF fill, COLORREF border)
	{
		FillRound(hdc, rect, radius, fill, border);
	}

	void Glyph(HDC hdc, WCHAR glyph, const CRect& rect, int px, COLORREF color)
	{
		DrawGlyph(hdc, glyph, rect, px, color);
	}
}
