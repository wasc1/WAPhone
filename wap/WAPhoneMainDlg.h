// WAPhone - extensoes da janela principal (MainDlg).
//
// O codigo fica em wap/WAPhoneMainDlg.cpp. Os arquivos do MicroSIP recebem
// apenas ganchos de uma linha, marcados com "// WAPHONE":
//   mainDlg.h   -> WAPHONE_MAINDLG_MEMBERS (no fim da classe MainDlg)
//   mainDlg.cpp -> WAPHONE_MAINDLG_MESSAGE_MAP e chamadas WAPhone*()

#pragma once

// IDs de comando do WAPhone. Ficam longe das faixas usadas pelo MicroSIP
// em Resource.h (ate ~40500) e abaixo de 0xE000 (reservado ao MFC).
#define ID_WAPHONE_TOGGLE_COMPACT 45001
#define ID_WAPHONE_THEME_SYSTEM   45010
#define ID_WAPHONE_THEME_LIGHT    45011
#define ID_WAPHONE_THEME_DARK     45012
#define ID_WAPHONE_SPEEDDIAL      45020

// Declaracoes injetadas na classe MainDlg.
#define WAPHONE_MAINDLG_MEMBERS \
public: \
	void WAPhoneBeforeCreate(); \
	void WAPhoneAfterInitUI(); \
	void WAPhoneAdjustInitialSize(int& width, int& height, int compactWidth, int compactHeight); \
	void WAPhoneAppendMenuItems(CMenu* menu); \
	void WAPhoneApplyTheme(); \
	void WAPhoneApplyLayout(bool save); \
	void WAPhoneLayoutPanel(); \
	int WAPhonePanelWidth(); \
	afx_msg void OnWAPhoneThemeMode(UINT id); \
	afx_msg void OnWAPhoneToggleCompactMode(); \
	afx_msg void OnWAPhoneToggleSpeedDial();

// Entradas injetadas no BEGIN_MESSAGE_MAP de MainDlg.
#define WAPHONE_MAINDLG_MESSAGE_MAP \
	ON_COMMAND_RANGE(ID_WAPHONE_THEME_SYSTEM, ID_WAPHONE_THEME_DARK, &MainDlg::OnWAPhoneThemeMode) \
	ON_COMMAND(ID_WAPHONE_TOGGLE_COMPACT, &MainDlg::OnWAPhoneToggleCompactMode) \
	ON_BN_CLICKED(ID_WAPHONE_SPEEDDIAL, &MainDlg::OnWAPhoneToggleSpeedDial)
