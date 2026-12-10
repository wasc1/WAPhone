#include "stdafx.h"
#include "settings.h"
#include "wap/WAPhoneSettings.h"

namespace
{
	const TCHAR* kSection = _T("WAPhone");
	// Versoes anteriores gravavam estas chaves na secao [Settings].
	const TCHAR* kLegacySection = _T("Settings");

	bool g_loaded = false;
	bool g_darkTheme = false;
	bool g_compactMode = false;

	bool ReadBool(LPCTSTR key)
	{
		int legacy = GetPrivateProfileInt(kLegacySection, key, 0, accountSettings.iniFile);
		return GetPrivateProfileInt(kSection, key, legacy, accountSettings.iniFile) != 0;
	}

	void WriteBool(LPCTSTR key, bool value)
	{
		WritePrivateProfileString(kSection, key, value ? _T("1") : _T("0"), accountSettings.iniFile);
	}

	void EnsureLoaded()
	{
		if (g_loaded) {
			return;
		}
		g_darkTheme = ReadBool(_T("uiDarkTheme"));
		g_compactMode = ReadBool(_T("uiCompactMode"));
		g_loaded = true;
	}
}

namespace WAPhoneSettings
{
	bool DarkTheme()
	{
		EnsureLoaded();
		return g_darkTheme;
	}

	void SetDarkTheme(bool value)
	{
		EnsureLoaded();
		g_darkTheme = value;
		WriteBool(_T("uiDarkTheme"), value);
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
		WriteBool(_T("uiCompactMode"), value);
	}
}
