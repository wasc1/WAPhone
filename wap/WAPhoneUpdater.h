// WAPhone - verificacao de atualizacao via GitHub Releases.
//
// Fluxo (opcao A): consulta a ultima Release do repositorio configurado em
// WAPHONE_GITHUB_REPO (wap/WAPhoneBranding.h), compara a tag (ex.: v1.2.0)
// com WAPHONE_VERSION e, se houver versao nova, pergunta ao usuario e abre a
// pagina da Release no navegador. Nada e baixado ou instalado automaticamente.
//
// Ganchos em mainDlg.cpp: inicio de CmainDlg::CheckUpdates() e de
// CmainDlg::OnUpdateCheckerLoaded(). A frequencia da verificacao continua
// sendo a configuracao original do MicroSIP (Settings > updates).

#pragma once

#include "global.h"

namespace WAPhoneUpdater
{
	// Dispara a consulta assincrona. A resposta chega em hWnd via 'message'.
	// showResult: true quando o usuario pediu a verificacao pelo menu.
	void Check(HWND hWnd, UINT message, bool& showResult);

	// Trata a resposta e libera 'response'.
	void HandleResponse(HWND hWnd, URLGetAsyncData* response, bool& showResult);

	// Compara versoes "1.2.3" / "v1.2.3". Retorna <0, 0 ou >0.
	int CompareVersions(const CString& a, const CString& b);
}
