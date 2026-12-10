"""Membuat 18 clip suara angka Indonesia untuk soundbox.

Alur per kata:
  edge-tts (suara neural Microsoft, id-ID) -> MP3
  ffmpeg  -> potong hening awal & akhir -> WAV PCM 16 kHz mono 16-bit

Pakai:
  pip install edge-tts      (dan ffmpeg ada di PATH)
  python tools/make_clips.py [--voice id-ID-GadisNeural] [--out assets/audio]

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

import edge_tts

# nama file (tanpa .wav) -> teks yang diucapkan
WORDS = {
    "satu": "satu", "dua": "dua", "tiga": "tiga", "empat": "empat",
    "lima": "lima", "enam": "enam", "tujuh": "tujuh", "delapan": "delapan",
    "sembilan": "sembilan", "sepuluh": "sepuluh", "sebelas": "sebelas",
    "belas": "belas", "puluh": "puluh", "seratus": "seratus", "ratus": "ratus",
    "seribu": "seribu", "ribu": "ribu", "rupiah": "rupiah",
}

# Potong hening di awal, balik, potong lagi (= akhir), balik lagi.
TRIM = ("silenceremove=start_periods=1:start_threshold=-42dB:start_silence=0.01,"
        "areverse,"
        "silenceremove=start_periods=1:start_threshold=-42dB:start_silence=0.03,"
        "areverse,"
        "apad=pad_dur=0.04")                 # 40 ms jeda alami antar kata


async def tts(text: str, voice: str, rate: str, path: pathlib.Path) -> None:
    await edge_tts.Communicate(text, voice, rate=rate).save(str(path))


def convert(src: pathlib.Path, dst: pathlib.Path) -> None:
    subprocess.run(
        ["ffmpeg", "-y", "-loglevel", "error", "-i", str(src),
         "-af", TRIM,
         "-ar", "16000", "-ac", "1", "-c:a", "pcm_s16le",
         "-map_metadata", "-1", "-fflags", "+bitexact", "-flags:a", "+bitexact",
         str(dst)],
        check=True)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--voice", default="id-ID-GadisNeural")
    ap.add_argument("--rate", default="+10%")
    ap.add_argument("--out", default="assets/audio")
    args = ap.parse_args()

    out = pathlib.Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    total = 0
    with tempfile.TemporaryDirectory() as tmp:
        for name, text in WORDS.items():
            mp3 = pathlib.Path(tmp) / f"{name}.mp3"
            wav = out / f"{name}.wav"
            asyncio.run(tts(text, args.voice, args.rate, mp3))
            convert(mp3, wav)
            with wave.open(str(wav)) as w:
                assert (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (16000, 1, 2)
                ms = w.getnframes() * 1000 // w.getframerate()
            size = wav.stat().st_size
            total += size
            print(f"{wav.name:14s} {ms:4d} ms  {size:6d} B")
    print(f"total {total / 1024:.0f} KB, {len(WORDS)} clip")
    return 0


if __name__ == "__main__":
    sys.exit(main())
