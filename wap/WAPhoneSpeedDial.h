// WAPhone - discagem rapida.
//
// Painel lateral com ate 20 atalhos (nome + numero). Um clique liga para o
// numero; o botao direito edita, move ou remove. Os atalhos ficam na secao
// [WAPhone] do .ini (SpeedDial1Name, SpeedDial1Number, ...). Quando o PABX
// envia presenca (BLF), cada botao mostra o estado do ramal.

#pragma once

class MainDlg;

namespace WAPhoneSpeedDial
{
	const int kMaxEntries = 20;
	const int kPanelWidth = 250;

	void Create(MainDlg* dlg);
	HWND PanelHwnd();

	bool IsOpen();
	void SetOpen(bool open);
	void Invalidate();

	// Ganchos de presenca em mainDlg.cpp (Subscribe, Unsubscribe, onBuddyState).
	void Subscribe();
	void ResetPresence();
	void PresenceReceived(const CString& buddyNumber, int image, bool ringing);
}
