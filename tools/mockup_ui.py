"""Mockup PNG layar 240x320 (digambar 2x) untuk diskusi UX sebelum XML diubah.

    python tools/mockup_ui.py   ->  docs/design/idle_v2.png

Warna & font mengikuti components/ui/editor/globals.xml.
"""
import pathlib

from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
FONT = ROOT / "components/ui/editor/fonts/Montserrat-Medium.ttf"
OUT = ROOT / "docs/design/idle_v2.png"

S = 2                      # skala gambar
W, H = 240, 320            # ukuran layar asli

C = {
    "bg": "#0F172A", "panel": "#1E293B", "line": "#334155", "text": "#F1F5F9",
    "muted": "#94A3B8", "accent": "#E11D48", "ok": "#22C55E", "warn": "#F59E0B",
    "danger": "#EF4444", "white": "#FFFFFF",
}


def f(size):
    return ImageFont.truetype(str(FONT), size * S)


class Screen:
    def __init__(self):
        self.img = Image.new("RGB", (W * S, H * S), C["bg"])
        self.d = ImageDraw.Draw(self.img)

    def rect(self, x, y, w, h, fill=None, r=0, outline=None, width=1):
        self.d.rounded_rectangle([x * S, y * S, (x + w) * S - 1, (y + h) * S - 1],
                                 radius=r * S, fill=fill, outline=outline, width=width * S)

    def text(self, x, y, s, size=14, color="text", anchor="la"):
        self.d.text((x * S, y * S), s, font=f(size), fill=C.get(color, color), anchor=anchor)

    def tw(self, s, size):
        return self.d.textlength(s, font=f(size)) / S

    def line(self, pts, color="text", width=2):
        self.d.line([(x * S, y * S) for x, y in pts], fill=C.get(color, color),
                    width=width * S, joint="curve")

    # -------------------------------------------------------------- status bar
    def status_bar(self):
        self.rect(0, 0, W, 22, fill=C["panel"])
        for i, h in enumerate((4, 6, 8, 10)):
            self.rect(6 + i * 5, 16 - h, 3, h, fill=C["ok"] if i < 3 else C["line"], r=1)
        self.text(27, 11, "4G", 11, "muted", "lm")
        self.text(W / 2 - 6, 11, "MQTT Online", 11, "ok", "mm")
        # kanan ke kiri: jam, persen, ikon baterai (posisi dihitung dari lebar teks)
        x = W - 6
        self.text(x, 11, "12:34", 11, "text", "rm")
        x -= self.tw("12:34", 11) + 6
        self.text(x, 11, "87%", 11, "text", "rm")
        x -= self.tw("87%", 11) + 4
        self.rect(x - 2, 9, 2, 3, fill=C["muted"])
        self.rect(x - 18, 6, 16, 9, outline=C["muted"], r=2)
        self.rect(x - 16, 8, 10, 5, fill=C["muted"])

    # ------------------------------------------------------------------ ikon
    def chevron_right(self, x, y, color="muted"):
        self.line([(x, y - 5), (x + 5, y), (x, y + 5)], color, 2)

    def chevron_left(self, x, y, color="text"):
        self.line([(x + 5, y - 6), (x, y), (x + 5, y + 6)], color, 2)

    def keypad_icon(self, x, y, color):
        for r in range(3):
            for c in range(3):
                self.rect(x + c * 5, y + r * 5, 3, 3, fill=C[color], r=1)

    def qr_icon(self, x, y, color):
        for dx, dy in ((0, 0), (9, 0), (0, 9)):
            self.rect(x + dx, y + dy, 6, 6, outline=C[color], r=1)
        self.rect(x + 10, y + 10, 2, 2, fill=C[color])
        self.rect(x + 13, y + 13, 2, 2, fill=C[color])

    def backspace(self, cx, cy, color="text"):
        x0, x1 = cx - 10, cx + 10
        pts = [(x0, cy), (x0 + 6, cy - 7), (x1, cy - 7), (x1, cy + 7), (x0 + 6, cy + 7), (x0, cy)]
        self.line(pts, color, 2)
        self.line([(cx - 1, cy - 3), (cx + 5, cy + 3)], color, 2)
        self.line([(cx + 5, cy - 3), (cx - 1, cy + 3)], color, 2)


# ============================================================ A · Idle (baru)
def idle():
    s = Screen()
    s.status_bar()
    # nama panjang berjalan (marquee): di gambar terlihat terpotong di tepi
    s.text(8, 30, "WARUNG KOPI ENDUL BEN", 18)
    s.text(8, 58, "PILIH NOMINAL", 10, "muted")
    s.text(232, 58, "3 trx hari ini", 10, "muted", "ra")
    for i, label in enumerate(("Rp 15.000", "Rp 25.500", "Rp 50.000")):
        y = 80 + i * 54
        s.rect(8, y, 224, 46, fill=C["panel"], r=10)
        s.text(22, y + 23, label, 20, "text", "lm")
        s.chevron_right(212, y + 23)

    # baris aksi
    y = 248
    # ikon di atas, teks di bawah: muat di tombol selebar 106 px
    s.rect(10, y, 106, 46, outline=C["accent"], r=10, width=1)
    s.keypad_icon(56, y + 8, "accent")
    s.text(63, y + 34, "Nominal lain", 11, "accent", "mm")

    s.rect(124, y, 106, 46, fill=C["panel"], r=10)
    s.qr_icon(169, y + 7, "text")
    s.text(177, y + 34, "QR Statis", 11, "text", "mm")
    return s.img


# ============================================== A2 · Nominal lain (keypad penuh)
def custom(amount_text, valid, hint):
    s = Screen()
    s.status_bar()

    # header: judul + petunjuk swipe (bukan tombol)
    s.text(8, 38, "Nominal lain", 16, "text", "lm")
    s.text(232, 38, "< geser kanan", 10, "muted", "rm")

    # tampilan nominal
    s.rect(10, 54, 220, 56, fill=C["panel"], r=10,
           outline=None if valid else C["danger"], width=1)
    s.text(20, 62, "Rp", 12, "muted")
    s.text(220, 92, amount_text, 28, "text" if valid else "danger", "rm")
    s.text(12, 115, hint, 11, "muted" if valid else "danger")

    # keypad 3x4
    keys = ["1", "2", "3", "4", "5", "6", "7", "8", "9", "000", "0", "<x"]
    for i, k in enumerate(keys):
        col, row = i % 3, i // 3
        x, y = 10 + col * 75, 134 + row * 35
        s.rect(x, y, 70, 30, fill=C["panel"], r=8)
        if k == "<x":
            s.backspace(x + 35, y + 15)
        else:
            s.text(x + 35, y + 15, k, 18 if k != "000" else 16, "text", "mm")

    # aksi utama
    s.rect(10, 276, 220, 36, fill=C["accent"] if valid else C["line"], r=10)
    s.text(W / 2, 294, "Tampilkan QR", 14, "white" if valid else "muted", "mm")
    return s.img


# ======================================================================= poster
def main():
    shots = [
        ("A · Idle", "Tap nominal = langsung QR.\nKustom & QR statis di bawah.", idle()),
        ("A2 · Nominal lain", "Usap kanan = kembali. 000 = ribuan.\nTahan hapus = kosongkan.",
         custom("125.000", True, "Min Rp 1  ·  Maks Rp 999.999")),
        ("A2 · Error", "Di luar batas: merah,\ntombol QR nonaktif.",
         custom("1.250.000", False, "Melebihi batas Rp 999.999")),
    ]
    gap, top, bottom = 56, 90, 150
    pw = len(shots) * W * S + (len(shots) + 1) * gap
    ph = top + H * S + bottom
    poster = Image.new("RGB", (pw, ph), "#E7E2D8")
    d = ImageDraw.Draw(poster)
    d.text((gap, 34), "QRIS Soundbox · Idle v2 (240x320, digambar 2x)", font=f(14), fill="#1F2937")

    for i, (title, note, img) in enumerate(shots):
        x = gap + i * (W * S + gap)
        d.rounded_rectangle([x - 10, top - 10, x + W * S + 10, top + H * S + 10],
                            radius=28, fill="#111827")
        poster.paste(img, (x, top))
        d.text((x, top + H * S + 30), title, font=f(13), fill="#111827")
        d.multiline_text((x, top + H * S + 68), note, font=f(10), fill="#4B5563", spacing=8)

    # panah alur
    for i in range(len(shots) - 1):
        x0 = gap + (i + 1) * (W * S + gap) - gap + 10
        y = top + H * S // 2
        d.line([(x0, y), (x0 + gap - 22, y)], fill="#6B7280", width=4)
        d.polygon([(x0 + gap - 22, y - 9), (x0 + gap - 8, y), (x0 + gap - 22, y + 9)], fill="#6B7280")

    OUT.parent.mkdir(parents=True, exist_ok=True)
    poster.save(OUT)
    print(OUT)


if __name__ == "__main__":
    main()
