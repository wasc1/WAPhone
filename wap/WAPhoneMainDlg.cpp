// WAPhone - extensoes da janela principal (CmainDlg).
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

// Inicio de CmainDlg::OnCreate, antes da criacao dos controles.
void CmainDlg::WAPhoneBeforeCreate()
{
	CMFCButton::EnableWindowsTheming(FALSE);
	WAPhoneTheme::SetDark(WAPhoneSettings::DarkTheme());
}

// Logo apos CmainDlg::InitUI() em OnCreate.
void CmainDlg::WAPhoneAfterInitUI()
{
	WAPhoneApplyTheme();
	WAPhoneApplyLayout(false);
}

// Ajusta o tamanho inicial da janela calculado pelo MicroSIP.
void CmainDlg::WAPhoneAdjustInitialSize(int& width, int& height, int compactWidth, int compactHeight)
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
void CmainDlg::WAPhoneAppendMenuItems(CMenu* menu)
{
	menu->AppendMenu(MF_STRING | (WAPhoneSettings::DarkTheme() ? MF_CHECKED : 0), ID_WAPHONE_TOGGLE_THEME, Translate(_T("Dark Theme")));
	menu->AppendMenu(MF_STRING | (WAPhoneSettings::CompactMode() ? MF_CHECKED : 0), ID_WAPHONE_TOGGLE_COMPACT, Translate(_T("Compact Mode")));
}

void CmainDlg::WAPhoneApplyTheme()
{
	WAPhoneTheme::SetDark(WAPhoneSettings::DarkTheme());

	if (pageCalls) {
		CListCtrl* calls = (CListCtrl*)pageCalls->GetDlgItem(IDC_CALLS);
		if (calls) {
			calls->SetBkColor(WAPhoneTheme::Surface());
			calls->SetTextBkColor(WAPhoneTheme::Surface());
			calls->SetTextColor(WAPhoneTheme::Text());
			calls->Invalidate();
		}
		pageCalls->Invalidate(TRUE);
	}
	if (pageContacts) {
		CListCtrl* contacts = (CListCtrl*)pageContacts->GetDlgItem(IDC_CONTACTS);
		if (contacts) {
			contacts->SetBkColor(WAPhoneTheme::Surface());
			contacts->SetTextBkColor(WAPhoneTheme::Surface());
			contacts->SetTextColor(WAPhoneTheme::Text());
			contacts->Invalidate();
		}
		pageContacts->Invalidate(TRUE);
	}
	if (pageDialer) {
		pageDialer->Invalidate(TRUE);
	}
	Invalidate(TRUE);
}

void CmainDlg::WAPhoneApplyLayout(bool save)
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

void CmainDlg::OnWAPhoneToggleTheme()
{
	WAPhoneSettings::SetDarkTheme(!WAPhoneSettings::DarkTheme());
	WAPhoneApplyTheme();
}

void CmainDlg::OnWAPhoneToggleCompactMode()
{
	WAPhoneSettings::SetCompactMode(!WAPhoneSettings::CompactMode());
	WAPhoneApplyLayout(true);
}
