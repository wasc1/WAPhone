#include "stdafx.h"
#include "define.h"
#include "global.h"
#include "langpack.h"
#include "json.h"
#include "wap/WAPhoneUpdater.h"

namespace
{
	const int kMaxNotesLength = 1500;

	bool IsConfigured()
	{
		return CString(_T(WAPHONE_GITHUB_REPO)).Find(_T('/')) > 0;
	}

	CString RepoUrl()
	{
		return CString(_T("https://github.com/")) + _T(WAPHONE_GITHUB_REPO);
	}

	void ShowInfo(HWND hWnd, LPCTSTR text)
	{
		::MessageBox(hWnd, Translate((LPTSTR)text), _T(_GLOBAL_NAME_VISIBLE), MB_ICONINFORMATION);
	}

	CString JsonString(const Json::Value& root, const char* key)
	{
		if (root.isMember(key) && root[key].isString()) {
			return MSIP::Utf8DecodeUni(root[key].asCString());
		}
		return CString();
	}
}

namespace WAPhoneUpdater
{
	void Check(HWND hWnd, UINT message, bool& showResult)
	{
		if (!IsConfigured()) {
			if (showResult) {
				ShowInfo(hWnd, _T("Update checking is not configured for WAPhone yet."));
			}
			showResult = false;
			return;
		}
		CString url;
		url.Format(_T("https://api.github.com/repos/%s/releases/latest"), _T(WAPHONE_GITHUB_REPO));
		// O WinINet ja envia User-Agent (nome do aplicativo), exigido pela API do GitHub.
		CString headers = _T("Accept: application/vnd.github+json");
		URLGetAsync(url, hWnd, message, false, _T(""), headers);
	}

	void HandleResponse(HWND hWnd, URLGetAsyncData* response, bool& showResult)
	{
		bool found = false;
		bool failed = true;

		if (response && response->statusCode == 200 && !response->body.IsEmpty()) {
			Json::Value root;
			Json::Reader reader;
			if (reader.parse((LPCSTR)response->body, root, false) && root.isObject()) {
				CString tag = JsonString(root, "tag_name");
				CString pageUrl = JsonString(root, "html_url");
				CString notes = JsonString(root, "body");
				// Seguranca: so abre paginas de Release do proprio repositorio.
				CString allowedPrefix = RepoUrl() + _T("/releases/");
				bool urlAllowed = pageUrl.Left(allowedPrefix.GetLength()).CompareNoCase(allowedPrefix) == 0;
				if (!tag.IsEmpty() && urlAllowed) {
					failed = false;
					if (CompareVersions(tag, _T(WAPHONE_VERSION)) > 0) {
						found = true;
						CString caption;
						caption.Format(_T("%s %s"), _T(_GLOBAL_NAME_VISIBLE), Translate(_T("Update Available")));
						CString message;
						message.Format(_T("%s %s\r\n\r\n%s"), _T(_GLOBAL_NAME_VISIBLE), (LPCTSTR)tag, Translate(_T("Do you want to update now?")));
						notes.Trim();
						if (!notes.IsEmpty()) {
							if (notes.GetLength() > kMaxNotesLength) {
								notes = notes.Left(kMaxNotesLength) + _T("...");
							}
							message.AppendFormat(_T("\r\n\r\n%s"), (LPCTSTR)notes);
						}
						if (::MessageBox(hWnd, message, caption, MB_YESNO | MB_ICONQUESTION) == IDYES) {
							MSIP::OpenURL(pageUrl);
						}
					}
				}
			}
		}
		else if (response && response->statusCode == 404) {
			// Repositorio sem nenhuma Release publicada ainda.
			failed = false;
		}
		delete response;

		if (showResult && !found) {
			ShowInfo(hWnd, failed ? _T("Could not check for updates.") : _T("No new version found"));
		}
		showResult = false;
	}

	int CompareVersions(const CString& a, const CString& b)
	{
		CString va = a;
		CString vb = b;
		va.Trim();
		vb.Trim();
		va.TrimLeft(_T("vV"));
		vb.TrimLeft(_T("vV"));
		LPCTSTR pa = va;
		LPCTSTR pb = vb;
		for (int i = 0; i < 4; i++) {
			int na = _ttoi(pa);
			int nb = _ttoi(pb);
			if (na != nb) {
				return na < nb ? -1 : 1;
			}
			// avanca para o proximo componente (depois do '.'), se houver
			LPCTSTR da = _tcschr(pa, _T('.'));
			LPCTSTR db = _tcschr(pb, _T('.'));
			pa = da ? da + 1 : _T("");
			pb = db ? db + 1 : _T("");
		}
		return 0;
	}
}
