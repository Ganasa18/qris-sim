#include "store_bind.h"

#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "osal.h"
#include "qris_tlv.h"
#include "qris_ui_gen.h" /* subject_* hasil export Editor */
#include "rupiah_format.h"

#define WIB_OFFSET_S (7 * 3600)

/* Tulis subject hanya kalau nilainya benar-benar berubah, supaya widget
 * yang ter-bind tidak digambar ulang tanpa perlu. */
static void set_int(lv_subject_t *s, int32_t v)
{
    if (lv_subject_get_int(s) != v)
    {
        lv_subject_set_int(s, v);
    }
}

static void set_str(lv_subject_t *s, const char *text)
{
    if (strcmp(lv_subject_get_string(s), text) != 0)
    {
        lv_subject_copy_string(s, text);
    }
}

void store_bind_init(void)
{
    qris_t q;
    char name[32] = "MERCHANT";
    if (qris_parse(APP_QRIS_BASE, &q) == QRIS_OK)
    {
        qris_get_str(&q, 59, name, sizeof name); /* tag 59 = nama merchant */
    }
    lv_subject_copy_string(&subject_merchant, name);
}

static const char *boot_text(net_status_t n)
{
    switch (n)
    {
    case NET_SYNCING_TIME:
        return "Sinkronisasi waktu (NTP)...";
    case NET_CONNECTING:
        return "Menghubungkan ke broker...";
    case NET_ONLINE:
        return "Terhubung";
    case NET_OFFLINE:
        return "Offline, mencoba lagi...";
    case NET_ERROR:
        return "Gagal sinkron waktu";
    }
    return "";
}

static const char *toast_text(toast_kind_t t)
{
    switch (t)
    {
    case TOAST_CANCELLED:
        return "Pembayaran dibatalkan";
    case TOAST_EXPIRED:
        return "QR kedaluwarsa (30 detik)";
    case TOAST_DUPLICATE:
        return "Notifikasi duplikat diabaikan";
    case TOAST_INVALID_PAYLOAD:
        return "Payload pembayaran ditolak";
    case TOAST_QUEUE_FULL:
        return "Antrean suara penuh";
    case TOAST_QR_ERROR:
        return "Gagal membuat QR";
    case TOAST_NONE:
        break;
    }
    return "";
}

static int32_t toast_kind(toast_kind_t t) /* 0 info, 1 warn, 2 error */
{
    switch (t)
    {
    case TOAST_DUPLICATE:
        return 0;
    case TOAST_CANCELLED:
    case TOAST_EXPIRED:
        return 1;
    default:
        return 2;
    }
}

static void clock_text(bool synced, char *out, size_t len)
{
    /* Jam:menit saja (WIB). Teks hanya berubah tiap menit, jadi label jam
     * tidak digambar ulang setiap detik (set_str membandingkan isi lama). */
    int64_t s = osal_wall_time_ms() / 1000 + WIB_OFFSET_S;
    int n;
    if (!synced || s < 0)
    {
        n = snprintf(out, len, "--:--");      /* belum NTP / jam tidak masuk akal */
    }
    else
    {
        unsigned sod = (unsigned)(s % 86400);
        n = snprintf(out, len, "%02u:%02u", sod / 3600, (sod / 60) % 60);
    }
    if (n < 0 || (size_t)n >= len)
    {
        out[0] = '\0';                         /* jangan tampilkan teks terpotong */
    }
}

void store_bind_apply(const app_state_t *cur, bool force)
{
    char buf[48];
    (void)force; /* set_int/set_str sudah membandingkan nilai lama */

    /* status bar */
    set_int(&subject_signal, cur->signal_bars);
    set_int(&subject_battery, cur->battery_pct);
    set_int(&subject_online, cur->net == NET_ONLINE ? 1 : 0);
    set_int(&subject_speaker, cur->speaker_active ? 1 : 0);
    clock_text(cur->rtc_synced, buf, sizeof buf);
    set_str(&subject_clock_hm, buf);

    /* boot / loading / error */
    set_str(&subject_boot_text, boot_text(cur->net));
    set_int(&subject_boot_error, (cur->net == NET_ERROR || cur->net == NET_OFFLINE) ? 1 : 0);

    /* idle */
    set_int(&subject_tx_count, (int32_t)cur->tx_count_today);
    if (rupiah_format_plain(cur->keypad_value, buf, sizeof buf) >= 0) /* "Rp" ada di XML */
    {
        set_str(&subject_keypad_text, buf);
    }
    set_int(&subject_input_error, (int32_t)cur->input_error);

    /* payment */
    if (cur->pay_amount > 0 && rupiah_format(cur->pay_amount, buf, sizeof buf) >= 0)
    {
        set_str(&subject_pay_amount, buf);
    }
    set_int(&subject_countdown, cur->countdown_s);

    /* success */
    if (cur->success.amount > 0 && rupiah_format(cur->success.amount, buf, sizeof buf) >= 0)
    {
        set_str(&subject_success_amount, buf);
        set_str(&subject_success_trx, cur->success.trx_id);
    }

    /* failed: nominal masuk vs nominal QR yang sedang ditunggu */
    if (cur->route == ROUTE_FAILED)
    {
        if (rupiah_format(cur->failed.amount, buf, sizeof buf) >= 0)
        {
            set_str(&subject_fail_received, buf);
        }
        if (rupiah_format(cur->pay_amount, buf, sizeof buf) >= 0)
        {
            set_str(&subject_fail_expected, buf);
        }
        set_str(&subject_fail_trx, cur->failed.trx_id);
    }

    /* toast */
    if (cur->toast != TOAST_NONE)
    {
        set_str(&subject_toast_text, toast_text(cur->toast));
        set_int(&subject_toast_kind, toast_kind(cur->toast));
    }
    set_int(&subject_toast_visible, cur->toast != TOAST_NONE ? 1 : 0);
}

void store_bind_screen(lv_obj_t *screen, const app_state_t *cur)
{
    lv_obj_t *qr = lv_obj_find_by_name(screen, "qr");
    if (qr != NULL && cur->qr_payload[0] != '\0')
    {
        lv_qrcode_update(qr, cur->qr_payload, (uint32_t)strlen(cur->qr_payload));
    }
}
