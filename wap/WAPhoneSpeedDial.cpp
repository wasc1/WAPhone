#include "stdafx.h"
#include "resource.h"
#include "mainDlg.h"
#include "settings.h"
#include "langpack.h"
#include "global.h"
#include "wap/WAPhoneSpeedDial.h"
#include "wap/WAPhoneTheme.h"
#include "wap/WAPhoneSettings.h"

#include <vector>
#include <dwmapi.h>
#include <uxtheme.h>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

namespace
{
	struct Entry
	{
		CString name;
		CString number;
		int image;
		bool ringing;
	};

	std::vector<Entry> g_entries;
	MainDlg* g_dlg = NULL;
	bool g_open = false;
	CWnd* g_panel = NULL;

	const UINT kPanelId = 45021;
	const UINT_PTR kBlinkTimer = 1;
	const WCHAR kGlyphAdd = 0xE710;

	int Scale(int value)
	{
		return MulDiv(value, dpiY, 96);
	}

	void Load()
	{
		g_entries.clear();
		for (int i = 1; i <= WAPhoneSpeedDial::kMaxEntries; i++) {
			CString key;
			key.Format(_T("SpeedDial%dNumber"), i);
			CString number = WAPhoneSettings::GetString(key);
			if (number.IsEmpty()) {
				continue;
			}
			key.Format(_T("SpeedDial%dName"), i);
			Entry entry;
			entry.name = WAPhoneSettings::GetString(key);
			entry.number = number;
			entry.image = -1;
			entry.ringing = false;
			if (entry.name.IsEmpty()) {
				entry.name = number;
			}
			g_entries.push_back(entry);
		}
	}

	void Save()
	{
		for (int i = 1; i <= WAPhoneSpeedDial::kMaxEntries; i++) {
			bool used = i <= (int)g_entries.size();
			CString key;
			key.Format(_T("SpeedDial%dName"), i);
			WAPhoneSettings::SetString(key, used ? (LPCTSTR)g_entries[i - 1].name : NULL);
			key.Format(_T("SpeedDial%dNumber"), i);
			WAPhoneSettings::SetString(key, used ? (LPCTSTR)g_entries[i - 1].number : NULL);
		}
	}

	CString Formatted(const CString& number)
	{
		CString copy = number;
		CString commands;
		return FormatNumber(copy, &commands, true);
	}

	void SubscribeNumber(const CString& number)
	{
		if (g_dlg && g_dlg->isSubscribed) {
			g_dlg->SubsribeNumber(number);
		}
	}

	void UnsubscribeNumber(const CString& number)
	{
		if (!g_dlg || !g_dlg->isSubscribed) {
			return;
		}
		CString formatted = Formatted(number);
		for (size_t i = 0; i < g_entries.size(); i++) {
			if (Formatted(g_entries[i].number) == formatted) {
				return;
			}
		}
		g_dlg->UnsubscribeNumber(number);
	}

	COLORREF PresenceColor(int image, bool& visible)
	{
		visible = true;
		if (image >= MSIP_CONTACT_ICON_UNKNOWN_STARRED) {
			image -= MSIP_CONTACT_ICON_UNKNOWN_STARRED - MSIP_CONTACT_ICON_UNKNOWN;
		}
		switch (image) {
		case MSIP_CONTACT_ICON_ONLINE:
			return WAPhoneTheme::Success();
		case MSIP_CONTACT_ICON_AWAY:
			return WAPhoneTheme::Warning();
		case MSIP_CONTACT_ICON_ON_THE_PHONE:
		case MSIP_CONTACT_ICON_BUSY:
			return WAPhoneTheme::Danger();
		case MSIP_CONTACT_ICON_OFFLINE:
			return WAPhoneTheme::DisabledText();
		}
		visible = false;
		return CLR_INVALID;
	}

	// ------------------------------------------------------------------
	// Janela "Nome / Numero", montada em memoria (sem recurso .rc).

	class DialogTemplate
	{
	public:
		void Header(short cx, short cy, WORD count)
		{
			DWORD style = DS_MODALFRAME | DS_SETFONT | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
			Dword(style);
			Dword(0);
			m_data.push_back(count);
			m_data.push_back(0);
			m_data.push_back(0);
			m_data.push_back((WORD)cx);
			m_data.push_back((WORD)cy);
			m_data.push_back(0);
			m_data.push_back(0);
			String(L"");
			m_data.push_back(9);
			String(L"Segoe UI");
		}

		void Item(DWORD style, short x, short y, short cx, short cy, WORD id, WORD cls)
		{
			if (m_data.size() % 2) {
				m_data.push_back(0);
			}
			Dword(style | WS_CHILD | WS_VISIBLE);
			Dword(0);
			m_data.push_back((WORD)x);
			m_data.push_back((WORD)y);
			m_data.push_back((WORD)cx);
			m_data.push_back((WORD)cy);
			m_data.push_back(id);
			m_data.push_back(0xFFFF);
			m_data.push_back(cls);
			String(L"");
			m_data.push_back(0);
		}

		LPCDLGTEMPLATE Get() const
		{
			return (LPCDLGTEMPLATE)&m_data[0];
		}

	private:
		void Dword(DWORD value)
		{
			m_data.push_back(LOWORD(value));
			m_data.push_back(HIWORD(value));
		}

		void String(LPCWSTR text)
		{
			while (*text) {
				m_data.push_back(*text++);
			}
			m_data.push_back(0);
		}

		std::vector<WORD> m_data;
	};
}

const WORD kClassButton = 0x0080;
const WORD kClassEdit = 0x0081;
const WORD kClassStatic = 0x0082;
const UINT kIdNameLabel = 1001;
const UINT kIdName = 1002;
const UINT kIdNumberLabel = 1003;
const UINT kIdNumber = 1004;

class WAPhoneSpeedDialEditDlg : public CDialog
{
public:
	WAPhoneSpeedDialEditDlg(CWnd* parent, const CString& title)
		: m_title(title)
	{
		m_template.Header(200, 94, 6);
		m_template.Item(SS_LEFT, 8, 8, 184, 9, kIdNameLabel, kClassStatic);
		m_template.Item(WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 8, 19, 184, 14, kIdName, kClassEdit);
		m_template.Item(SS_LEFT, 8, 39, 184, 9, kIdNumberLabel, kClassStatic);
		m_template.Item(WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 8, 50, 184, 14, kIdNumber, kClassEdit);
		m_template.Item(WS_TABSTOP | BS_DEFPUSHBUTTON, 88, 72, 50, 15, IDOK, kClassButton);
		m_template.Item(WS_TABSTOP | BS_PUSHBUTTON, 142, 72, 50, 15, IDCANCEL, kClassButton);
		InitModalIndirect(m_template.Get(), parent);
	}

	CString m_name;
	CString m_number;

protected:
	BOOL OnInitDialog() override
	{
		CDialog::OnInitDialog();
		SetWindowText(m_title);
		SetDlgItemText(kIdNameLabel, CString(Translate(_T("Name"))) + _T(":"));
		SetDlgItemText(kIdNumberLabel, CString(Translate(_T("Number"))) + _T(":"));
		SetDlgItemText(IDOK, Translate(_T("OK")));
		SetDlgItemText(IDCANCEL, Translate(_T("Cancel")));
		SetDlgItemText(kIdName, m_name);
		SetDlgItemText(kIdNumber, m_number);

		BOOL dark = WAPhoneTheme::IsDark() ? TRUE : FALSE;
		DwmSetWindowAttribute(m_hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
		UINT themed[] = { IDOK, IDCANCEL, kIdName, kIdNumber };
		for (int i = 0; i < _countof(themed); i++) {
			bool button = themed[i] == IDOK || themed[i] == IDCANCEL;
			LPCWSTR name = button ? (dark ? L"DarkMode_Explorer" : L"Explorer") : (dark ? L"DarkMode_CFD" : L"CFD");
			SetWindowTheme(GetDlgItem(themed[i])->GetSafeHwnd(), name, NULL);
		}

		GotoDlgCtrl(GetDlgItem(kIdName));
		return FALSE;
	}

	void OnOK() override
	{
		GetDlgItemText(kIdName, m_name);
		GetDlgItemText(kIdNumber, m_number);
		m_name.Trim();
		m_number.Trim();
		if (m_number.IsEmpty()) {
			MessageBeep(MB_ICONWARNING);
			GotoDlgCtrl(GetDlgItem(kIdNumber));
			return;
		}
		if (m_name.IsEmpty()) {
			m_name = m_number;
		}
		CDialog::OnOK();
	}

	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
	{
		return WAPhoneTheme::CtlColor(pDC, nCtlColor, CDialog::OnCtlColor(pDC, pWnd, nCtlColor));
	}

	DECLARE_MESSAGE_MAP()

private:
	CString m_title;
	DialogTemplate m_template;
};

BEGIN_MESSAGE_MAP(WAPhoneSpeedDialEditDlg, CDialog)
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

// ----------------------------------------------------------------------
// Painel com os botoes

class WAPhoneSpeedDialPanel : public CWnd
{
public:
	WAPhoneSpeedDialPanel()
		: m_hot(-1), m_pressed(-1), m_tracking(false), m_blinkOn(true), m_timer(0), m_lastClickTick(0), m_lastClickIndex(-1)
	{
	}

	BOOL CreatePanel(CWnd* parent)
	{
		CString cls = AfxRegisterWndClass(0, ::LoadCursor(NULL, IDC_ARROW), NULL, NULL);
		return CreateEx(0, cls, _T(""), WS_CHILD | WS_CLIPSIBLINGS, CRect(0, 0, 0, 0), parent, kPanelId);
	}

	void UpdateBlink()
	{
		bool ringing = false;
		for (size_t i = 0; i < g_entries.size(); i++) {
			ringing = ringing || g_entries[i].ringing;
		}
		if (ringing && !m_timer) {
			m_blinkOn = true;
			m_timer = SetTimer(kBlinkTimer, 500, NULL);
		}
		else if (!ringing && m_timer) {
			KillTimer(m_timer);
			m_timer = 0;
			m_blinkOn = true;
		}
	}

protected:
	int SlotCount() const
	{
		int count = (int)g_entries.size();
		return count < WAPhoneSpeedDial::kMaxEntries ? count + 1 : count;
	}

	int Header() const
	{
		return Scale(34);
	}

	CRect ItemRect(int index) const
	{
		CRect client;
		GetClientRect(&client);
		int margin = Scale(10);
		int gap = Scale(8);
		int rows = (SlotCount() + 1) / 2;
		int avail = client.Height() - Header() - margin;
		int height = rows ? (avail - gap * (rows - 1)) / rows : 0;
		if (height < Scale(30)) {
			gap = Scale(4);
			height = rows ? (avail - gap * (rows - 1)) / rows : 0;
		}
		if (height > Scale(46)) {
			height = Scale(46);
		}
		if (height < Scale(20)) {
			height = Scale(20);
		}
		int left = 1 + margin;
		int width = (client.Width() - left - margin - gap) / 2;
		int col = index % 2;
		int row = index / 2;
		int x = left + col * (width + gap);
		int y = Header() + row * (height + gap);
		return CRect(x, y, x + width, y + height);
	}

	int HitTest(CPoint point) const
	{
		for (int i = 0; i < SlotCount(); i++) {
			if (ItemRect(i).PtInRect(point)) {
				return i;
			}
		}
		return -1;
	}

	void DrawItem(HDC hdc, int index)
	{
		CRect rect = ItemRect(index);
		bool hot = index == m_hot;
		bool pressed = index == m_pressed && hot;
		float radius = (float)Scale(10);
		COLORREF hoverEdge = WAPhoneTheme::Blend(WAPhoneTheme::Border(), WAPhoneTheme::Accent(), 35);

		if (index >= (int)g_entries.size()) {
			COLORREF fill = pressed ? WAPhoneTheme::SurfacePressed() : (hot ? WAPhoneTheme::SurfaceHover() : WAPhoneTheme::Window());
			WAPhoneTheme::Rounded(hdc, rect, radius, fill, hot ? hoverEdge : WAPhoneTheme::Border());
			COLORREF color = hot ? WAPhoneTheme::Accent() : WAPhoneTheme::MutedText();
			CString text = Translate(_T("Add"));
			HGDIOBJ old = SelectObject(hdc, WAPhoneTheme::Font(Scale(12), FW_SEMIBOLD));
			CRect measure(0, 0, 0, 0);
			DrawText(hdc, text, -1, &measure, DT_CALCRECT | DT_SINGLELINE);
			int glyph = Scale(12);
			int gap = Scale(6);
			int total = glyph + gap + measure.Width();
			int x = rect.left + (rect.Width() - total) / 2;
			WAPhoneTheme::Glyph(hdc, kGlyphAdd, CRect(x, rect.top, x + glyph, rect.bottom), glyph, color);
			SelectObject(hdc, WAPhoneTheme::Font(Scale(12), FW_SEMIBOLD));
			SetTextColor(hdc, color);
			CRect textRect(x + glyph + gap, rect.top, rect.right, rect.bottom);
			DrawText(hdc, text, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
			SelectObject(hdc, old);
			return;
		}

		const Entry& entry = g_entries[index];
		COLORREF fill = pressed ? WAPhoneTheme::SurfacePressed() : (hot ? WAPhoneTheme::SurfaceHover() : WAPhoneTheme::Surface());
		WAPhoneTheme::Rounded(hdc, rect, radius, fill, hot ? hoverEdge : WAPhoneTheme::Border());

		int left = rect.left + Scale(10);
		bool dotVisible = false;
		COLORREF dot = PresenceColor(entry.image, dotVisible);
		if (dotVisible) {
			int d = Scale(8);
			int y = rect.top + (rect.Height() - d) / 2;
			if (!entry.ringing || m_blinkOn) {
				WAPhoneTheme::Rounded(hdc, CRect(left, y, left + d, y + d), d / 2.0f, entry.ringing ? WAPhoneTheme::Accent() : dot);
			}
			left += d + Scale(7);
		}

		CRect textRect(left, rect.top, rect.right - Scale(8), rect.bottom);
		bool twoLines = rect.Height() >= Scale(38) && entry.name != entry.number;
		HGDIOBJ old = SelectObject(hdc, WAPhoneTheme::Font(Scale(12), FW_SEMIBOLD));
		SetTextColor(hdc, WAPhoneTheme::Text());
		if (twoLines) {
			int lineGap = Scale(1);
			int nameH = Scale(16);
			int numberH = Scale(14);
			int top = rect.top + (rect.Height() - nameH - numberH - lineGap) / 2;
			CRect nameRect(textRect.left, top, textRect.right, top + nameH);
			DrawText(hdc, entry.name, -1, &nameRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
			SelectObject(hdc, WAPhoneTheme::Font(Scale(11), FW_NORMAL));
			SetTextColor(hdc, WAPhoneTheme::MutedText());
			CRect numberRect(textRect.left, top + nameH + lineGap, textRect.right, top + nameH + lineGap + numberH);
			DrawText(hdc, entry.number, -1, &numberRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
		}
		else {
			DrawText(hdc, entry.name, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
		}
		SelectObject(hdc, old);
	}

	afx_msg void OnPaint()
	{
		CPaintDC paint(this);
		CRect client;
		GetClientRect(&client);
		HDC target = paint.GetSafeHdc();
		HDC hdc = CreateCompatibleDC(target);
		HBITMAP bitmap = CreateCompatibleBitmap(target, client.Width() > 0 ? client.Width() : 1, client.Height() > 0 ? client.Height() : 1);
		HGDIOBJ oldBitmap = SelectObject(hdc, bitmap);
		SetBkMode(hdc, TRANSPARENT);

		CDC* dc = CDC::FromHandle(hdc);
		dc->FillSolidRect(client, WAPhoneTheme::Window());
		dc->FillSolidRect(0, 0, 1, client.Height(), WAPhoneTheme::Border());

		int margin = Scale(10);
		HGDIOBJ oldFont = SelectObject(hdc, WAPhoneTheme::Font(Scale(12), FW_SEMIBOLD));
		SetTextColor(hdc, WAPhoneTheme::MutedText());
		CRect title(1 + margin, 0, client.right - margin, Header());
		DrawText(hdc, Translate(_T("Speed Dial")), -1, &title, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		CString count;
		count.Format(_T("%d/%d"), (int)g_entries.size(), WAPhoneSpeedDial::kMaxEntries);
		SelectObject(hdc, WAPhoneTheme::Font(Scale(11), FW_NORMAL));
		DrawText(hdc, count, -1, &title, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		SelectObject(hdc, oldFont);

		for (int i = 0; i < SlotCount(); i++) {
			DrawItem(hdc, i);
		}

		BitBlt(target, 0, 0, client.Width(), client.Height(), hdc, 0, 0, SRCCOPY);
		SelectObject(hdc, oldBitmap);
		DeleteObject(bitmap);
		DeleteDC(hdc);
	}

	afx_msg BOOL OnEraseBkgnd(CDC*)
	{
		return TRUE;
	}

	afx_msg void OnSize(UINT type, int cx, int cy)
	{
		CWnd::OnSize(type, cx, cy);
		Invalidate(FALSE);
	}

	afx_msg void OnMouseMove(UINT flags, CPoint point)
	{
		int hit = HitTest(point);
		if (hit != m_hot) {
			m_hot = hit;
			Invalidate(FALSE);
		}
		if (!m_tracking) {
			TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, m_hWnd, 0 };
			TrackMouseEvent(&tme);
			m_tracking = true;
		}
		CWnd::OnMouseMove(flags, point);
	}

	afx_msg void OnMouseLeave()
	{
		m_tracking = false;
		m_hot = -1;
		Invalidate(FALSE);
	}

	afx_msg void OnLButtonDown(UINT flags, CPoint point)
	{
		m_pressed = HitTest(point);
		if (m_pressed >= 0) {
			SetCapture();
		}
		Invalidate(FALSE);
		CWnd::OnLButtonDown(flags, point);
	}

	afx_msg void OnLButtonUp(UINT flags, CPoint point)
	{
		int pressed = m_pressed;
		m_pressed = -1;
		if (GetCapture() == this) {
			ReleaseCapture();
		}
		Invalidate(FALSE);
		int hit = HitTest(point);
		if (hit >= 0 && hit == pressed) {
			// Sem CS_DBLCLKS um clique duplo chegaria como dois cliques: liga uma vez so.
			DWORD now = GetTickCount();
			if (hit == m_lastClickIndex && now - m_lastClickTick < GetDoubleClickTime()) {
				return;
			}
			m_lastClickIndex = hit;
			m_lastClickTick = now;
			Activate(hit);
		}
	}

	afx_msg void OnRButtonUp(UINT flags, CPoint point)
	{
		int hit = HitTest(point);
		if (hit < 0) {
			return;
		}
		if (hit >= (int)g_entries.size()) {
			AddEntry();
			return;
		}
		enum { CmdCall = 1, CmdEdit, CmdUp, CmdDown, CmdRemove };
		CMenu menu;
		menu.CreatePopupMenu();
		menu.AppendMenu(MF_STRING, CmdCall, Translate(_T("Call")));
		menu.AppendMenu(MF_STRING, CmdEdit, Translate(_T("Edit")));
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING | (hit > 0 ? 0 : MF_GRAYED), CmdUp, Translate(_T("Move Up")));
		menu.AppendMenu(MF_STRING | (hit + 1 < (int)g_entries.size() ? 0 : MF_GRAYED), CmdDown, Translate(_T("Move Down")));
		menu.AppendMenu(MF_SEPARATOR);
		menu.AppendMenu(MF_STRING, CmdRemove, Translate(_T("Delete")));
		ClientToScreen(&point);
		int cmd = menu.TrackPopupMenu(TPM_RETURNCMD | TPM_RIGHTBUTTON, point.x, point.y, this);
		switch (cmd) {
		case CmdCall:
			Activate(hit);
			break;
		case CmdEdit:
			EditEntry(hit);
			break;
		case CmdUp:
			std::swap(g_entries[hit], g_entries[hit - 1]);
			Save();
			break;
		case CmdDown:
			std::swap(g_entries[hit], g_entries[hit + 1]);
			Save();
			break;
		case CmdRemove:
			RemoveEntry(hit);
			break;
		}
		Invalidate(FALSE);
	}

	afx_msg void OnTimer(UINT_PTR id)
	{
		if (id == kBlinkTimer) {
			m_blinkOn = !m_blinkOn;
			Invalidate(FALSE);
			return;
		}
		CWnd::OnTimer(id);
	}

	void PostNcDestroy() override
	{
		g_panel = NULL;
		delete this;
	}

	void Activate(int index)
	{
		if (index >= (int)g_entries.size()) {
			AddEntry();
			return;
		}
		if (g_dlg) {
			g_dlg->MakeCall(g_entries[index].number, false, false, false, g_entries[index].name);
		}
	}

	void AddEntry()
	{
		if ((int)g_entries.size() >= WAPhoneSpeedDial::kMaxEntries) {
			return;
		}
		WAPhoneSpeedDialEditDlg dlg(GetParent(), Translate(_T("New Speed Dial")));
		if (dlg.DoModal() != IDOK) {
			return;
		}
		Entry entry;
		entry.name = dlg.m_name;
		entry.number = dlg.m_number;
		entry.image = -1;
		entry.ringing = false;
		g_entries.push_back(entry);
		Save();
		SubscribeNumber(entry.number);
		Invalidate(FALSE);
	}

	void EditEntry(int index)
	{
		WAPhoneSpeedDialEditDlg dlg(GetParent(), Translate(_T("Edit Speed Dial")));
		dlg.m_name = g_entries[index].name;
		dlg.m_number = g_entries[index].number;
		if (dlg.DoModal() != IDOK) {
			return;
		}
		CString oldNumber = g_entries[index].number;
		g_entries[index].name = dlg.m_name;
		g_entries[index].number = dlg.m_number;
		if (oldNumber != dlg.m_number) {
			g_entries[index].image = -1;
			g_entries[index].ringing = false;
			UnsubscribeNumber(oldNumber);
			SubscribeNumber(dlg.m_number);
		}
		Save();
		UpdateBlink();
	}

	void RemoveEntry(int index)
	{
		CString question;
		question.Format(_T("%s\r\n\r\n%s"), (LPCTSTR)CString(Translate(_T("Remove this speed dial?"))), (LPCTSTR)g_entries[index].name);
		if (GetParent()->MessageBox(question, _T(_GLOBAL_NAME_VISIBLE), MB_YESNO | MB_ICONQUESTION) != IDYES) {
			return;
		}
		CString number = g_entries[index].number;
		g_entries.erase(g_entries.begin() + index);
		Save();
		UnsubscribeNumber(number);
		UpdateBlink();
	}

	DECLARE_MESSAGE_MAP()

private:
	int m_hot;
	int m_pressed;
	bool m_tracking;
	bool m_blinkOn;
	UINT_PTR m_timer;
	DWORD m_lastClickTick;
	int m_lastClickIndex;
};

BEGIN_MESSAGE_MAP(WAPhoneSpeedDialPanel, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_RBUTTONUP()
	ON_WM_TIMER()
END_MESSAGE_MAP()

namespace WAPhoneSpeedDial
{
	void Create(MainDlg* dlg)
	{
		g_dlg = dlg;
		g_open = WAPhoneSettings::SpeedDialOpen();
		Load();
		WAPhoneSpeedDialPanel* panel = new WAPhoneSpeedDialPanel();
		if (!panel->CreatePanel(dlg)) {
			delete panel;
			return;
		}
		g_panel = panel;
		panel->ShowWindow(g_open ? SW_SHOWNA : SW_HIDE);
	}

	HWND PanelHwnd()
	{
		return g_panel ? g_panel->GetSafeHwnd() : NULL;
	}

	bool IsOpen()
	{
		return g_open;
	}

	void SetOpen(bool open)
	{
		g_open = open;
		WAPhoneSettings::SetSpeedDialOpen(open);
		if (g_panel) {
			g_panel->ShowWindow(open ? SW_SHOWNA : SW_HIDE);
		}
	}

	void Invalidate()
	{
		if (g_panel) {
			g_panel->Invalidate(FALSE);
		}
	}

	void Subscribe()
	{
		for (size_t i = 0; i < g_entries.size(); i++) {
			SubscribeNumber(g_entries[i].number);
		}
	}

	void ResetPresence()
	{
		for (size_t i = 0; i < g_entries.size(); i++) {
			g_entries[i].image = -1;
			g_entries[i].ringing = false;
		}
		if (g_panel) {
			((WAPhoneSpeedDialPanel*)g_panel)->UpdateBlink();
		}
		Invalidate();
	}

	void PresenceReceived(const CString& buddyNumber, int image, bool ringing)
	{
		bool changed = false;
		for (size_t i = 0; i < g_entries.size(); i++) {
			if (Formatted(g_entries[i].number) == buddyNumber) {
				changed = changed || g_entries[i].image != image || g_entries[i].ringing != ringing;
				g_entries[i].image = image;
				g_entries[i].ringing = ringing;
			}
		}
		if (changed) {
			if (g_panel) {
				((WAPhoneSpeedDialPanel*)g_panel)->UpdateBlink();
			}
			Invalidate();
		}
	}
}
