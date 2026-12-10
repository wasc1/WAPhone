#include "stdafx.h"
#include "settings.h"
#include "wap/WAPhoneSettings.h"

namespace
{
	const TCHAR* kSection = _T("WAPhone");
	// Versoes anteriores gravavam estas chaves na secao [Settings].
	const TCHAR* kLegacySection = _T("Settings");

	bool g_loaded = false;
	int g_themeMode = 0;
	bool g_compactMode = false;
	bool g_speedDialOpen = false;

	bool ReadBool(LPCTSTR key)
	{
		int legacy = GetPrivateProfileInt(kLegacySection, key, 0, accountSettings.iniFile);
		return GetPrivateProfileInt(kSection, key, legacy, accountSettings.iniFile) != 0;
	}

	void WriteInt(LPCTSTR key, int value)
	{
		CString str;
		str.Format(_T("%d"), value);
		WritePrivateProfileString(kSection, key, str, accountSettings.iniFile);
	}

	void EnsureLoaded()
	{
		if (g_loaded) {
			return;
		}
		// uiDarkTheme=1 (versao 1.0.0) vira "escuro"; sem preferencia, segue o Windows.
		int legacyMode = ReadBool(_T("uiDarkTheme")) ? 2 : 0;
		g_themeMode = GetPrivateProfileInt(kSection, _T("uiThemeMode"), legacyMode, accountSettings.iniFile);
		if (g_themeMode < 0 || g_themeMode > 2) {
			g_themeMode = 0;
		}
		g_compactMode = ReadBool(_T("uiCompactMode"));
		g_speedDialOpen = GetPrivateProfileInt(kSection, _T("uiSpeedDialOpen"), 0, accountSettings.iniFile) != 0;
		g_loaded = true;
	}
}

namespace WAPhoneSettings
{
	int ThemeMode()
	{
		EnsureLoaded();
		return g_themeMode;
	}

	void SetThemeMode(int value)
	{
		EnsureLoaded();
		g_themeMode = value;
		WriteInt(_T("uiThemeMode"), value);
	}

	bool CompactMode()
	{
		EnsureLoaded();
		return g_compactMode;
	}

	void SetCompactMode(bool value)
	{
		EnsureLoaded();
		g_compactMode = value;
		WriteInt(_T("uiCompactMode"), value ? 1 : 0);
	}

	bool SpeedDialOpen()
	{
		EnsureLoaded();
		return g_speedDialOpen;
	}

	void SetSpeedDialOpen(bool value)
	{
		EnsureLoaded();
		g_speedDialOpen = value;
		WriteInt(_T("uiSpeedDialOpen"), value ? 1 : 0);
	}

	CString GetString(LPCTSTR key)
	{
		CString value;
		GetPrivateProfileString(kSection, key, _T(""), value.GetBuffer(1024), 1024, accountSettings.iniFile);
		value.ReleaseBuffer();
		return value;
	}

	void SetString(LPCTSTR key, LPCTSTR value)
	{
		WritePrivateProfileString(kSection, key, value && *value ? value : NULL, accountSettings.iniFile);
	}
}
