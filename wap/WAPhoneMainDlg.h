// WAPhone - extensoes da janela principal (CmainDlg).
//
// O codigo fica em wap/WAPhoneMainDlg.cpp. Os arquivos do MicroSIP recebem
// apenas ganchos de uma linha, marcados com "// WAPHONE":
//   mainDlg.h   -> WAPHONE_CMAINDLG_MEMBERS (no fim da classe CmainDlg)
//   mainDlg.cpp -> WAPHONE_CMAINDLG_MESSAGE_MAP e chamadas WAPhone*()

#pragma once

// IDs de comando do WAPhone. Ficam longe das faixas usadas pelo MicroSIP
// em Resource.h (ate ~40500) e abaixo de 0xE000 (reservado ao MFC).
#define ID_WAPHONE_TOGGLE_THEME   45000
#define ID_WAPHONE_TOGGLE_COMPACT 45001

// Declaracoes injetadas na classe CmainDlg.
#define WAPHONE_CMAINDLG_MEMBERS \
public: \
	void WAPhoneBeforeCreate(); \
	void WAPhoneAfterInitUI(); \
	void WAPhoneAdjustInitialSize(int& width, int& height, int compactWidth, int compactHeight); \
	void WAPhoneAppendMenuItems(CMenu* menu); \
	void WAPhoneApplyTheme(); \
	void WAPhoneApplyLayout(bool save); \
	afx_msg void OnWAPhoneToggleTheme(); \
	afx_msg void OnWAPhoneToggleCompactMode();

// Entradas injetadas no BEGIN_MESSAGE_MAP de CmainDlg.
#define WAPHONE_CMAINDLG_MESSAGE_MAP \
	ON_COMMAND(ID_WAPHONE_TOGGLE_THEME, &CmainDlg::OnWAPhoneToggleTheme) \
	ON_COMMAND(ID_WAPHONE_TOGGLE_COMPACT, &CmainDlg::OnWAPhoneToggleCompactMode)
