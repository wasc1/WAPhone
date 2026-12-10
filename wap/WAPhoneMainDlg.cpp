// WAPhone - extensoes da janela principal (MainDlg).
// Ver wap/WAPhoneMainDlg.h para a lista de ganchos nos arquivos do MicroSIP.

#include "stdafx.h"
#include "resource.h"
#include "mainDlg.h"
#include "settings.h"
#include "langpack.h"
#include "wap/WAPhoneTheme.h"
#include "wap/WAPhoneSettings.h"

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
	WAPhoneApplyTheme();
	WAPhoneApplyLayout(false);
}

// Ajusta o tamanho inicial da janela calculado pelo MicroSIP.
void MainDlg::WAPhoneAdjustInitialSize(int& width, int& height, int compactWidth, int compactHeight)
{
	if (WAPhoneSettings::CompactMode()) {
		width = compactWidth;
		height = compactHeight;
		return;
	}
	int expandedW = Scale(kExpandedWidth);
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
}

void MainDlg::WAPhoneApplyLayout(bool save)
{
	CRect rect;
	GetWindowRect(&rect);
	int targetW;
	int targetH;
	if (WAPhoneSettings::CompactMode()) {
		targetW = Scale(kCompactWidth);
		targetH = Scale(kCompactHeight);
	}
	else {
		targetW = rect.Width() > Scale(kExpandedWidth) ? rect.Width() : Scale(kExpandedWidth);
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
