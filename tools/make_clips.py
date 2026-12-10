"""Membuat 20 clip suara (18 angka + pembuka + penutup) untuk soundbox.

Alur per kata:
  edge-tts (suara neural Microsoft, id-ID) -> MP3
  ffmpeg  -> potong hening awal & akhir -> kompres + normalisasi kenyaringan
          -> WAV PCM 16 kHz mono 16-bit

Kenyaringan: TTS mentah rata-rata ~-19 dBFS (terlalu pelan di speaker kecil).
Setelah LOUD: bass di bawah 300 Hz dibuang, 3 kHz ditonjolkan, puncak
<= -1 dBFS (tanpa clipping), semua kata sama keras.
PENTING: --post-only harus dari WAV yang BELUM di-LOUD (hasil TRIM saja),
kalau tidak filter diterapkan dua kali.

Pakai:
  pip install edge-tts      (dan ffmpeg ada di PATH)
  python tools/make_clips.py [--voice id-ID-GadisNeural] [--out assets/audio]
  python tools/make_clips.py --post-only     # proses ulang WAV yg ada, tanpa TTS
  python tools/make_clips.py --only diterima netzme   # buat clip tertentu saja
  python tools/make_clips.py --voice id-ID-ArdiNeural # suara TTS lain (pria)
  python tools/make_clips.py --from rekaman/          # rekaman sendiri / voice clone
                                                      # (rekaman/satu.wav, dua.mp3, ...)

Catatan lisensi: suara dihasilkan layanan TTS Microsoft Edge (online).
Lihat THIRD_PARTY_LICENSES.md.
"""

import argparse
import asyncio
import pathlib
import subprocess
import sys
import tempfile
import wave

# nama file (tanpa .wav) -> teks yang diucapkan
WORDS = {
    "satu": "satu", "dua": "dua", "tiga": "tiga", "empat": "empat",
    "lima": "lima", "enam": "enam", "tujuh": "tujuh", "delapan": "delapan",
    "sembilan": "sembilan", "sepuluh": "sepuluh", "sebelas": "sebelas",
    "belas": "belas", "puluh": "puluh", "seratus": "seratus", "ratus": "ratus",
    "seribu": "seribu", "ribu": "ribu", "rupiah": "rupiah",
    # pembuka & penutup pengumuman (lihat APP_CLIP_PREFIX/SUFFIX di app_config.h)
    "diterima": "Pembayaran diterima",
    "netzme": "oleh netsmi",          # dieja fonetik: brand dibaca "netzmi"
}

# Potong hening di awal, balik, potong lagi (= akhir), balik lagi.
TRIM = ("silenceremove=start_periods=1:start_threshold=-42dB:start_silence=0.01,"
        "areverse,"
        "silenceremove=start_periods=1:start_threshold=-42dB:start_silence=0.03,"
        "areverse,"
        "apad=pad_dur=0.04")                 # 40 ms jeda alami antar kata


# Disetel untuk speaker kecil (tidak bisa membunyikan bass):
#   highpass 300 Hz : buang bass yang tidak terdengar tapi memakan amplitudo,
#                     sehingga kata bisa dinaikkan lebih tinggi tanpa pecah
#   equalizer 3 kHz : +5 dB di rentang paling peka telinga -> lebih jelas/nyaring
#   acompressor     : ratakan suku kata keras/pelan
#   loudnorm        : semua kata ke kenyaringan yang sama
#   alimiter x2     : naikkan +6 dB lalu tahan puncak di 0.89 (tidak clipping).
#                     Inilah yang benar-benar menambah kenyaringan: jarak
#                     puncak-ke-rata-rata dirapatkan. x3 lebih keras tapi
#                     mulai terdengar "ditekan".
# Diukur di rentang > 300 Hz (yang bisa dibunyikan speaker), rata-rata 18 clip:
#   TTS mentah -23.0 dB  ->  versi lama -16.1 dB  ->  versi ini -13.5 dB
LOUD = ("highpass=f=300:poles=2,"
        "equalizer=f=3000:t=q:w=1.2:g=5,"
        "acompressor=threshold=-28dB:ratio=4:attack=2:release=60:makeup=4,"
        "loudnorm=I=-10:TP=-1.5:LRA=4,"
        "alimiter=level_in=2:limit=0.89:attack=3:release=40:level=disabled")


async def tts(text: str, voice: str, rate: str, path: pathlib.Path) -> None:
    import edge_tts                          # hanya perlu kalau membuat ulang dari TTS
    await edge_tts.Communicate(text, voice, rate=rate).save(str(path))


def convert(src: pathlib.Path, dst: pathlib.Path, trim: bool = True) -> None:
    subprocess.run(
        ["ffmpeg", "-y", "-loglevel", "error", "-i", str(src),
         "-af", (TRIM + "," + LOUD) if trim else LOUD,
         "-ar", "16000", "-ac", "1", "-c:a", "pcm_s16le",
         "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact",
         str(dst)],
        check=True)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--voice", default="id-ID-GadisNeural")
    ap.add_argument("--rate", default="+10%")
    ap.add_argument("--out", default="assets/audio")
    ap.add_argument("--post-only", action="store_true",
                    help="jangan panggil TTS; terapkan LOUD ke WAV yang sudah ada")
    ap.add_argument("--only", nargs="+", metavar="NAMA",
                    help="hanya clip ini, mis. --only diterima netzme")
    ap.add_argument("--from", dest="src_dir", metavar="FOLDER",
                    help="pakai rekaman sendiri / voice clone: FOLDER/<nama>.(wav|mp3|m4a|ogg|flac), "
                         "diproses TRIM + LOUD -> 16 kHz mono")
    args = ap.parse_args()

    words = {k: v for k, v in WORDS.items() if not args.only or k in args.only}
    out = pathlib.Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    if args.src_dir:                         # cek dulu semua file ada, sebelum menimpa apa pun
        src_dir = pathlib.Path(args.src_dir)
        sources = {}
        for name in words:
            found = [src_dir / f"{name}.{ext}" for ext in ("wav", "mp3", "m4a", "ogg", "flac")
                     if (src_dir / f"{name}.{ext}").exists()]
            if not found:
                print(f"KURANG: {src_dir / name}.wav  (diucapkan: \"{words[name]}\")")
            else:
                sources[name] = found[0]
        if len(sources) != len(words):
            print("Tidak ada file yang diubah. Lengkapi rekaman di atas dulu.")
            return 1

    total = 0
    with tempfile.TemporaryDirectory() as tmp:
        for name, text in words.items():
            wav = out / f"{name}.wav"
            if args.src_dir:
                convert(sources[name], wav)  # rekaman luar: potong hening + LOUD
            elif args.post_only:
                src = pathlib.Path(tmp) / f"{name}_in.wav"
                src.write_bytes(wav.read_bytes())
                convert(src, wav, trim=False)
            else:
                mp3 = pathlib.Path(tmp) / f"{name}.mp3"
                asyncio.run(tts(text, args.voice, args.rate, mp3))
                convert(mp3, wav)
            with wave.open(str(wav)) as w:
                assert (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (16000, 1, 2)
                ms = w.getnframes() * 1000 // w.getframerate()
            size = wav.stat().st_size
            total += size
            print(f"{wav.name:14s} {ms:4d} ms  {size:6d} B")
    print(f"total {total / 1024:.0f} KB, {len(words)} clip")
    return 0


if __name__ == "__main__":
    sys.exit(main())
