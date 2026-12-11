/*
 * WAPhone - configuracao do pjproject (pjlib/include/pj/config_site.h).
 *
 * Copiado para a arvore do pjproject por scripts/Setup-Dependencies.ps1.
 * Altere aqui (e nao na copia) e rode o script novamente.
 */
#pragma once

#define PJ_HAS_IPV6 1

/* Video (chamadas de video do MicroSIP). */
#define PJMEDIA_HAS_VIDEO 1

/* Codec Opus (third_party/opus). */
#define PJMEDIA_HAS_OPUS_CODEC 1
/* opus.lib e ligado pelo projeto do WAPhone. */
#define PJMEDIA_AUTO_LINK_OPUS_LIBS 0

/* Codec G.729 via bcg729 (third_party/bcg729). */
#define PJMEDIA_HAS_BCG729 1
/* bcg729 compilado como biblioteca estatica (sem __declspec(dllimport)). */
#define BCG729_STATIC 1

/* TLS (contas com transport=tls) via Schannel, nativo do Windows. */
#define PJ_HAS_SSL_SOCK 1
#define PJ_SSL_SOCK_IMP PJ_SSL_SOCK_IMP_SCHANNEL
/* O buffer TLS do Schannel usa este tamanho: precisa caber um registro TLS inteiro (ate 16 KB). */
#define PJSIP_MAX_PKT_LEN 20000
