#pragma once

// Visual do WAPhone: paleta clara/escura e desenho dos controles.
// Os arquivos do MicroSIP chamam estas funcoes a partir de ganchos "// WAPHONE".

namespace WAPhoneTheme
{
	enum Mode
	{
		ModeSystem = 0,
		ModeLight = 1,
		ModeDark = 2
	};

	bool IsDark();
	bool SystemIsDark();

	// Decide o tema a partir da preferencia salva e do Windows.
	// Usado em CThemeDialog::ApplyTheme no lugar da leitura direta do registro.
	BOOL ResolveDark(BOOL systemDark);
	void Refresh();

	COLORREF Window();
	COLORREF Surface();
	COLORREF SurfaceHover();
	COLORREF SurfacePressed();
	COLORREF Border();
	COLORREF Text();
	COLORREF MutedText();
	COLORREF Accent();
	COLORREF AccentHover();
	COLORREF AccentText();
	COLORREF DisabledSurface();
	COLORREF DisabledText();
	COLORREF Success();
	COLORREF Danger();

	HBRUSH WindowBrush();
	HBRUSH SurfaceBrush();

	// Fundo de dialogos, textos estaticos e campos (WM_CTLCOLOR).
	HBRUSH CtlColor(CDC* pDC, UINT nCtlColor, HBRUSH defaultBrush);

	// Tecla do discador (CButtonDialer): numero centralizado, letras abaixo.
	void DrawDialerKey(LPDRAWITEMSTRUCT lpDIS, const CString& text, const CString& letters, bool forceNumeric, bool hot, int dpi);

	// Botao Ligar/Desligar (CButtonEx): pilula verde ou vermelha com icone.
	void DrawActionButton(CWnd* button, LPDRAWITEMSTRUCT lpDIS, bool hot);

	// Botoes DND/AA/CONF/REC (CButtonBottom): chip arredondado.
	void DrawChipButton(CWnd* button, LPDRAWITEMSTRUCT lpDIS, bool checked, bool hot, bool pushed);

	// Controle de volume (CLevelsSliderCtrl). Retorna true se desenhou.
	bool DrawSlider(CSliderCtrl* slider, NMCUSTOMDRAW* nmcd, LRESULT* result, bool active);

	// Barra de status da janela principal.
	void DrawStatusBackground(CDC* pDC, const CRect& rect);
	COLORREF StatusText();

	// Desenho proprio para a barra de abas e botoes de icone.
	void AttachTabControl(HWND tab);
	// color: cor fixa do icone (CLR_INVALID = cor do texto). checkedGlyph: icone quando marcado.
	void AttachIconButton(HWND button, WCHAR glyph, COLORREF color = CLR_INVALID, WCHAR checkedGlyph = 0);
	COLORREF Star();

	// Ajusta controles nativos (listas, cabecalhos, combobox) ao tema atual.
	void ApplyToChildren(HWND parent);

	// Utilitarios de desenho para os componentes do WAPhone.
	COLORREF Warning();
	COLORREF Blend(COLORREF a, COLORREF b, int percentB);
	HFONT Font(int px, int weight);
	void Rounded(HDC hdc, const CRect& rect, float radius, COLORREF fill, COLORREF border = CLR_INVALID);
	void Glyph(HDC hdc, WCHAR glyph, const CRect& rect, int px, COLORREF color);
}
