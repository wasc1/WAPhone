// WAPhone - extensoes da janela principal (MainDlg).
// Ver wap/WAPhoneMainDlg.h para a lista de ganchos nos arquivos do MicroSIP.

#include "stdafx.h"
#include "resource.h"
#include "mainDlg.h"
#include "settings.h"
#include "langpack.h"
#include "wap/WAPhoneTheme.h"
#include "wap/WAPhoneSettings.h"
#include "wap/WAPhoneSpeedDial.h"

namespace
{
	const int kCompactWidth = 210;
	const int kCompactHeight = 300;
	const int kExpandedWidth = 540;
	const int kExpandedHeight = 560;

	int Scale(int value)
	{
		return MulDiv(value, dpiY, 96);
	}

	HWND g_speedDialButton = NULL;

	// Largura minima que o MicroSIP aceita para a janela (OnGetMinMaxInfo).
	int MinTrackWidth(HWND hwnd)
	{
		MINMAXINFO info = {};
		::SendMessage(hwnd, WM_GETMINMAXINFO, 0, (LPARAM)&info);
		return info.ptMinTrackSize.x;
	}

	int CompactWidth(HWND hwnd)
	{
		int width = Scale(kCompactWidth);
		int minimum = MinTrackWidth(hwnd);
		return minimum > width ? minimum : width;
	}
	HWND g_tooltip = NULL;

	// Com o painel aberto, o MicroSIP recebe a largura sem o painel e monta o
	// layout (AutoMove) como numa janela menor; o painel ocupa o resto.
	LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR ref)
	{
		switch (msg) {
		case WM_SIZE: {
			int width = LOWORD(lParam);
			int panel = ((MainDlg*)ref)->WAPhonePanelWidth();
			if (wParam != SIZE_MINIMIZED && panel > 0 && width > panel) {
				lParam = MAKELPARAM(width - panel, HIWORD(lParam));
			}
			LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
			if (wParam != SIZE_MINIMIZED) {
				((MainDlg*)ref)->WAPhoneLayoutPanel();
			}
			return result;
		}
		case WM_NCDESTROY:
			RemoveWindowSubclass(hwnd, MainProc, id);
			break;
		}
		return DefSubclassProc(hwnd, msg, wParam, lParam);
	}
}

// Inicio de MainDlg::OnCreate, antes da criacao dos controles.
void MainDlg::WAPhoneBeforeCreate()
{
	CMFCButton::EnableWindowsTheming(FALSE);
	WAPhoneTheme::Refresh();
}

// Logo apos MainDlg::InitUI() em OnInitDialog.
void MainDlg::WAPhoneAfterInitUI()
{
	WAPhoneTheme::AttachTabControl(m_mainTab.GetSafeHwnd());
	WAPhoneTheme::AttachIconButton(m_ButtonMenu.GetSafeHwnd(), 0xE700);
	if (pageDialer) {
		struct { UINT id; WCHAR glyph; } buttons[] = {
			{ IDC_VIDEO_CALL, 0xE714 },
			{ IDC_MESSAGE, 0xE8BD },
			{ IDC_HOLD, 0xE769 },
			{ IDC_TRANSFER, 0xE72A },
			{ IDC_BUTTON_MUTE_OUTPUT, 0 },
			{ IDC_BUTTON_MUTE_INPUT, 0 },
		};
		for (int i = 0; i < _countof(buttons); i++) {
			CWnd* button = pageDialer->GetDlgItem(buttons[i].id);
			if (button) {
				WAPhoneTheme::AttachIconButton(button->GetSafeHwnd(), buttons[i].glyph);
			}
		}
	}

	// Botao da discagem rapida, ao lado do menu.
	CRect menu;
	m_ButtonMenu.GetWindowRect(&menu);
	ScreenToClient(&menu);
	g_speedDialButton = ::CreateWindowEx(0, _T("BUTTON"), _T(""),
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_CHECKBOX | BS_PUSHLIKE,
		menu.left - menu.Width() - Scale(4), menu.top, menu.Width(), menu.Height(),
		m_hWnd, (HMENU)(UINT_PTR)ID_WAPHONE_SPEEDDIAL, AfxGetInstanceHandle(), NULL);
	if (g_speedDialButton) {
		::SetWindowPos(g_speedDialButton, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		WAPhoneTheme::AttachIconButton(g_speedDialButton, 0xE734, WAPhoneTheme::Star(), 0xE735);
		::SendMessage(g_speedDialButton, BM_SETCHECK, WAPhoneSettings::SpeedDialOpen() ? BST_CHECKED : BST_UNCHECKED, 0);
		g_tooltip = ::CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, NULL, WS_POPUP | TTS_ALWAYSTIP,
			CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, m_hWnd, NULL, AfxGetInstanceHandle(), NULL);
		if (g_tooltip) {
			CString tip = Translate(_T("Speed Dial"));
			TOOLINFO ti = {};
			ti.cbSize = sizeof(ti);
			ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
			ti.hwnd = m_hWnd;
			ti.uId = (UINT_PTR)g_speedDialButton;
			ti.lpszText = (LPTSTR)(LPCTSTR)tip;
			::SendMessage(g_tooltip, TTM_ADDTOOL, 0, (LPARAM)&ti);
		}
	}
	WAPhoneSpeedDial::Create(this);
	SetWindowSubclass(m_hWnd, MainProc, 1, (DWORD_PTR)this);

	WAPhoneApplyTheme();
	WAPhoneApplyLayout(false);
	CRect client;
	GetClientRect(&client);
	SendMessage(WM_SIZE, IsZoomed() ? SIZE_MAXIMIZED : SIZE_RESTORED, MAKELPARAM(client.Width(), client.Height()));
}

// Ajusta o tamanho inicial da janela calculado pelo MicroSIP.
void MainDlg::WAPhoneAdjustInitialSize(int& width, int& height, int compactWidth, int compactHeight)
{
	if (WAPhoneSettings::CompactMode()) {
		width = compactWidth + WAPhonePanelWidth();
		height = compactHeight;
		return;
	}
	int expandedW = Scale(kExpandedWidth) + WAPhonePanelWidth();
	int expandedH = Scale(kExpandedHeight);
	if (width < expandedW) {
		width = expandedW;
	}
	if (height < expandedH) {
		height = expandedH;
	}
}

// Itens extras no menu principal (logo apos "Always on Top").
void MainDlg::WAPhoneAppendMenuItems(CMenu* menu)
{
	int mode = WAPhoneSettings::ThemeMode();
	CMenu theme;
	theme.CreatePopupMenu();
	theme.AppendMenu(MF_STRING, ID_WAPHONE_THEME_SYSTEM, Translate(_T("Follow Windows")));
	theme.AppendMenu(MF_STRING, ID_WAPHONE_THEME_LIGHT, Translate(_T("Light")));
	theme.AppendMenu(MF_STRING, ID_WAPHONE_THEME_DARK, Translate(_T("Dark")));
	theme.CheckMenuRadioItem(ID_WAPHONE_THEME_SYSTEM, ID_WAPHONE_THEME_DARK, ID_WAPHONE_THEME_SYSTEM + mode, MF_BYCOMMAND);
	menu->AppendMenu(MF_POPUP, (UINT_PTR)theme.Detach(), Translate(_T("Theme")));
	menu->AppendMenu(MF_STRING | (WAPhoneSettings::CompactMode() ? MF_CHECKED : 0), ID_WAPHONE_TOGGLE_COMPACT, Translate(_T("Compact Mode")));
}

// Chamado por MainDlg::ApplyTheme (abertura, troca no menu e troca de tema do Windows).
void MainDlg::WAPhoneApplyTheme()
{
	m_bar.SetTheme(WAPhoneTheme::IsDark());
	WAPhoneTheme::ApplyToChildren(m_hWnd);
	WAPhoneSpeedDial::Invalidate();
}

void MainDlg::WAPhoneApplyLayout(bool save)
{
	CRect rect;
	GetWindowRect(&rect);
	int targetW;
	int targetH;
	int panel = WAPhonePanelWidth();
	if (WAPhoneSettings::CompactMode()) {
		targetW = CompactWidth(m_hWnd) + panel;
		targetH = Scale(kCompactHeight);
	}
	else {
		targetW = rect.Width() > Scale(kExpandedWidth) + panel ? rect.Width() : Scale(kExpandedWidth) + panel;
		targetH = rect.Height() > Scale(kExpandedHeight) ? rect.Height() : Scale(kExpandedHeight);
	}

	SetWindowPos(NULL, 0, 0, targetW, targetH, SWP_NOMOVE | SWP_NOZORDER);
	if (pageDialer) {
		pageDialer->Invalidate(TRUE);
	}
	if (save) {
		accountSettings.mainW = targetW;
		accountSettings.mainH = targetH;
		AccountSettingsPendingSave();
	}
}

void MainDlg::OnWAPhoneThemeMode(UINT id)
{
	WAPhoneSettings::SetThemeMode(id - ID_WAPHONE_THEME_SYSTEM);
	ApplyTheme();
}

void MainDlg::OnWAPhoneToggleCompactMode()
{
	WAPhoneSettings::SetCompactMode(!WAPhoneSettings::CompactMode());
	WAPhoneApplyLayout(true);
}

int MainDlg::WAPhonePanelWidth()
{
	return WAPhoneSpeedDial::IsOpen() ? Scale(WAPhoneSpeedDial::kPanelWidth) : 0;
}

// Posiciona o painel na faixa da direita, o botao da discagem rapida ao lado
// do menu e estica a barra de status. Chamado depois de cada WM_SIZE.
void MainDlg::WAPhoneLayoutPanel()
{
	HWND panel = WAPhoneSpeedDial::PanelHwnd();
	if (!panel || !m_bar.GetSafeHwnd()) {
		return;
	}
	CRect client;
	GetClientRect(&client);
	int width = client.Width();
	int panelWidth = WAPhonePanelWidth();
	if (panelWidth >= width) {
		panelWidth = 0;
	}
	int rest = width - panelWidth;

	// A barra de status continua na largura toda.
	CRect r;
	m_bar.GetWindowRect(&r);
	ScreenToClient(&r);
	m_bar.SetWindowPos(NULL, 0, r.top, width, r.Height(), SWP_NOZORDER | SWP_NOACTIVATE);

	CRect menu;
	m_ButtonMenu.GetWindowRect(&menu);
	ScreenToClient(&menu);
	if (g_speedDialButton) {
		::SetWindowPos(g_speedDialButton, NULL, menu.left - menu.Width() - Scale(4), menu.top, menu.Width(), menu.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
	}

	CRect tab;
	m_mainTab.GetWindowRect(&tab);
	ScreenToClient(&tab);
	CRect bar;
	m_bar.GetWindowRect(&bar);
	ScreenToClient(&bar);
	::SetWindowPos(panel, NULL, rest, tab.bottom - 1, panelWidth, bar.top - tab.bottom + 1, SWP_NOZORDER | SWP_NOACTIVATE);
	::ShowWindow(panel, panelWidth > 0 ? SW_SHOWNA : SW_HIDE);
	m_mainTab.Invalidate(FALSE);
}

void MainDlg::OnWAPhoneToggleSpeedDial()
{
	bool open = !WAPhoneSpeedDial::IsOpen();
	int panel = Scale(WAPhoneSpeedDial::kPanelWidth);
	WAPhoneSpeedDial::SetOpen(open);
	if (g_speedDialButton) {
		::SendMessage(g_speedDialButton, BM_SETCHECK, open ? BST_CHECKED : BST_UNCHECKED, 0);
	}
	if (!IsZoomed() && !IsIconic()) {
		CRect rect;
		GetWindowRect(&rect);
		int minWidth = WAPhoneSettings::CompactMode() ? CompactWidth(m_hWnd) : Scale(kExpandedWidth);
		int target = open ? rect.Width() + panel : rect.Width() - panel;
		if (target < minWidth) {
			target = minWidth;
		}
		// Se o painel passar da borda do monitor, desloca a janela para a esquerda.
		int left = rect.left;
		MONITORINFO info = { sizeof(info) };
		if (GetMonitorInfo(MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST), &info)) {
			if (left + target > info.rcWork.right) {
				left = info.rcWork.right - target;
			}
			if (left < info.rcWork.left) {
				left = info.rcWork.left;
			}
		}
		SetWindowPos(NULL, left, rect.top, target, rect.Height(), SWP_NOZORDER);
	}
	// Recalcula o AutoMove mesmo que o tamanho da janela nao mude.
	CRect client;
	GetClientRect(&client);
	SendMessage(WM_SIZE, IsZoomed() ? SIZE_MAXIMIZED : SIZE_RESTORED, MAKELPARAM(client.Width(), client.Height()));
}
