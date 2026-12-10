// WAPhone - preferencias proprias.
//
// Gravadas na secao [WAPhone] do mesmo .ini do MicroSIP, para nao alterar
// settings.h / settings.cpp (arquivos que o MicroSIP modifica com frequencia).

#pragma once

namespace WAPhoneSettings
{
	// 0 = seguir o Windows, 1 = claro, 2 = escuro (WAPhoneTheme::Mode).
	int ThemeMode();
	void SetThemeMode(int value);

	bool CompactMode();
	void SetCompactMode(bool value);
}
