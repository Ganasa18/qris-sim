"""Kirim notifikasi pembayaran uji ke soundbox lewat MQTT (tanpa library tambahan).

Klien MQTT 3.1.1 minimal: CONNECT -> PUBLISH QoS 1 -> tunggu PUBACK -> DISCONNECT.
Cukup untuk menguji device/simulator tanpa memasang mosquitto atau MQTTX.

Contoh:
  python tools/pay_pub.py --topic soundbox/pay-yosua                 # Rp 25.500, trx baru
  python tools/pay_pub.py --topic soundbox/pay-yosua --amount 15000
  python tools/pay_pub.py --topic soundbox/pay-yosua --trx QRIS-TEST-001   # kirim 2x = uji duplikat
  python tools/pay_pub.py --topic soundbox/pay-yosua --burst 3         # 3 pembayaran beruntun
  python tools/pay_pub.py --topic soundbox/pay-yosua --raw "{bukan json"
"""

import argparse
import json
import random
import socket
import struct
import sys
import time


def _str(s: str) -> bytes:
    b = s.encode()
    return struct.pack("!H", len(b)) + b


def _remaining_len(n: int) -> bytes:
    out = bytearray()
    while True:
        byte, n = n % 128, n // 128
        out.append(byte | (0x80 if n else 0))
        if not n:
            return bytes(out)


def _packet(header: int, body: bytes) -> bytes:
    return bytes([header]) + _remaining_len(len(body)) + body


def _read_packet(sock: socket.socket) -> tuple[int, bytes]:
    header = sock.recv(1)
    if not header:
        raise ConnectionError("broker menutup koneksi")
    mult, length = 1, 0
    while True:
        b = sock.recv(1)[0]
        length += (b & 0x7F) * mult
        mult *= 128
        if not b & 0x80:
            break
    body = b""
    while len(body) < length:
        body += sock.recv(length - len(body))
    return header[0], body


def publish(host: str, port: int, topic: str, payloads: list[str], gap_s: float) -> None:
    with socket.create_connection((host, port), timeout=10) as sock:
        cid = f"pay-pub-{random.randint(0, 99999)}"
        connect = _str("MQTT") + bytes([4, 0x02]) + struct.pack("!H", 30) + _str(cid)
        sock.sendall(_packet(0x10, connect))
        typ, body = _read_packet(sock)
        if typ >> 4 != 2 or body[1] != 0:
            raise ConnectionError(f"CONNACK ditolak: {body!r}")

        for i, msg in enumerate(payloads, start=1):
            pkt_id = i
            pub = _str(topic) + struct.pack("!H", pkt_id) + msg.encode()
            sock.sendall(_packet(0x32, pub))            # PUBLISH QoS 1
            typ, body = _read_packet(sock)
            ok = typ >> 4 == 4 and struct.unpack("!H", body[:2])[0] == pkt_id
            print(f"{'OK ' if ok else '?? '} {topic} <- {msg}")
            if gap_s and i < len(payloads):
                time.sleep(gap_s)

        sock.sendall(_packet(0xE0, b""))                # DISCONNECT


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--host", default="broker.emqx.io")
    ap.add_argument("--port", type=int, default=1883)
    ap.add_argument("--topic", required=True, help="sama dengan CONFIG_QRIS_MQTT_TOPIC di device")
    ap.add_argument("--amount", type=int, default=25500)
    ap.add_argument("--trx", help="trx_id tetap (untuk uji duplikat); default: dibuat acak")
    ap.add_argument("--burst", type=int, default=1, help="jumlah pembayaran beruntun")
    ap.add_argument("--gap", type=float, default=0.3, help="jeda antar pesan burst (detik)")
    ap.add_argument("--raw", help="kirim teks apa adanya (uji payload rusak)")
    args = ap.parse_args()

    if args.raw is not None:
        payloads = [args.raw]
    else:
        day = time.strftime("%Y%m%d")
        payloads = []
        for _ in range(args.burst):
            trx = args.trx or f"QRIS-{day}-{random.randint(0, 99999):05d}"
            payloads.append(json.dumps(
                {"trx_id": trx, "amount": args.amount, "timestamp": int(time.time())},
                separators=(",", ":")))
    publish(args.host, args.port, args.topic, payloads, args.gap)
    return 0


if __name__ == "__main__":
    sys.exit(main())
