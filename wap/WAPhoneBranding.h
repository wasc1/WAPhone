// WAPhone - identidade do produto.
//
// Incluido no FINAL de const.h (gancho de 1 linha). Sobrescreve valores do
// MicroSIP sem editar as linhas originais, para que atualizacoes do MicroSIP
// (ex.: troca de _GLOBAL_VERSION) nao gerem conflito.
//
// Este arquivo tambem e lido pelo compilador de recursos (main.rc):
// use apenas #define / #undef aqui e mantenha o texto em ASCII.

#pragma once

#undef _GLOBAL_NAME
#define _GLOBAL_NAME "WAPhone"

#undef _GLOBAL_COMPANY
#define _GLOBAL_COMPANY "WAP"

// Versao do WAPhone, independente da versao do MicroSIP (_GLOBAL_VERSION).
// E comparada com a tag da ultima Release publicada no GitHub (ex.: v1.0.0).
// Aumente este numero a cada Release.
#define WAPHONE_VERSION "1.1.0"

// Repositorio no GitHub, no formato "dono/repositorio".
// Vazio = verificacao de atualizacao desativada.
#define WAPHONE_GITHUB_REPO "wasc1/WAPhone"

// Envio de crash reports para o servidor do MicroSIP: desativado.
#define WAPHONE_SEND_CRASH_REPORTS 0
