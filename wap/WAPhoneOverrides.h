// WAPhone - sobrescritas de define.h.
//
// Incluido no FINAL de define.h (gancho de 1 linha). Mantem os links do
// MicroSIP fora do WAPhone sem editar as linhas originais.
// Use apenas #define / #undef aqui e mantenha o texto em ASCII.

#pragma once

#undef _GLOBAL_MENU_WEBSITE
#define _GLOBAL_MENU_WEBSITE "https://github.com/wasc1/WAPhone"

// Pagina de downloads (aberta em erros de video/driver) e de problemas.
#undef _GLOBAL_MENU_DOWNLOADS
#define _GLOBAL_MENU_DOWNLOADS "https://github.com/wasc1/WAPhone/releases"

#undef _GLOBAL_MENU_ISSUES
#define _GLOBAL_MENU_ISSUES "https://github.com/wasc1/WAPhone/issues"

#undef _GLOBAL_MENU_HELP
#define _GLOBAL_MENU_HELP ""

#undef _GLOBAL_HELP_WEBSITE
#define _GLOBAL_HELP_WEBSITE ""

// O verificador original (servidor do MicroSIP) nao e usado:
// o WAPhone usa wap/WAPhoneUpdater.cpp (GitHub Releases).
#undef _GLOBAL_URL_CHECK_VERSION
#define _GLOBAL_URL_CHECK_VERSION ""

// Icones com o "W" da WAP (gerados por scripts\Build-Icons.ps1).
#undef _GLOBAL_ICON
#define _GLOBAL_ICON "wap\\res\\WAPhone.ico"

#undef _GLOBAL_ICON_INACTIVE
#define _GLOBAL_ICON_INACTIVE "wap\\res\\WAPhone-inactive.ico"
