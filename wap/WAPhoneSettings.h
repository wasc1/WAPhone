// WAPhone - preferencias proprias.
//
// Gravadas na secao [WAPhone] do mesmo .ini do MicroSIP, para nao alterar
// settings.h / settings.cpp (arquivos que o MicroSIP modifica com frequencia).

#pragma once

namespace WAPhoneSettings
{
	bool DarkTheme();
	void SetDarkTheme(bool value);

	bool CompactMode();
	void SetCompactMode(bool value);
}
