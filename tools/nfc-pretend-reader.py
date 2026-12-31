#!/usr/bin/env python3
"""A pretend NFC card reader, for trying cards with no reader (#892).

It is a PN532 on a pretend serial port, as frontend/src/nfc.cpp talks to a
real one. Point the frontend at the port's name and put cards on by typing:

    tools/nfc-pretend-reader.py /tmp/nfc
    CABINETOS_NFC=/tmp/nfc ./build/cabinetos-frontend ...

    on 4321       a card for RomM's game 4321
    on <a link>   a card with that link on it
    on blank      a card with nothing on it
    off           no card
    out           the reader pulled out
    in            and plugged in again, with the card it had
    wait 2.5      before the next line, so a list of lines can be piped in
    quit          (or the end of the input)
"""
import fcntl
import os
import pty
import sys
import termios
import threading
import time
import tty


def memory(link):
    """An NTAG215's pages, with a link on it as a phone writes one."""
    if link is None:
        message = b"\x03\x00\xfe"
    else:
        start, rest = 0, link
        for code, prefix in ((4, "https://"), (3, "http://")):
            if link.startswith(prefix):
                start, rest = code, link[len(prefix):]
        body = bytes([start]) + rest.encode()
        if len(body) < 256:
            record = b"\xd1\x01" + bytes([len(body)]) + b"U" + body
        else:
            record = b"\xc1\x01" + len(body).to_bytes(4, "big") + b"U" + body
        size = (bytes([len(record)]) if len(record) < 255
                else b"\xff" + len(record).to_bytes(2, "big"))
        message = b"\x03" + size + record + b"\xfe"
    return (b"\0" * 12 + b"\xe1\x10\x3e\x00" + message).ljust(540, b"\0")


class Reader:
    def __init__(self, path):
        self.path = path
        self.card = None        # (uid, memory)
        self.selected = None
        self.cards = {}
        self.fd = None

    def plug(self):
        if self.fd is not None:
            return
        self.fd, port = pty.openpty()
        tty.setraw(port)
        if os.path.islink(self.path):
            os.unlink(self.path)
        os.symlink(os.ttyname(port), self.path)
        self.selected = None
        # The port is held open here, so its own end coming and going (the
        # frontend looking again) is not this one's hang-up.
        threading.Thread(target=self.serve, args=(self.fd, port), daemon=True).start()

    def pull(self):
        if self.fd is None:
            return
        os.unlink(self.path)
        fd, self.fd = self.fd, None
        os.close(fd)

    def put(self, what):
        link = {"blank": None}.get(what, what)
        if link and link.isdigit():
            link = "https://romm.example/rom/" + link
        # One card, one number of its own.
        uid = self.cards.setdefault(what, b"\x04" + (len(self.cards) + 1).to_bytes(6, "big"))
        self.selected = None
        self.card = (uid, memory(link))

    def answer(self, body):
        card, command = self.card, body[1]
        if command == 0x02:
            return b"\x32\x01\x06\x07"
        if command == 0x4A:
            self.selected = card
            return b"\x01\x01\0\x44\0\x07" + card[0] if card else b"\0"
        if command == 0x40:
            page = body[4] * 4
            if not card or self.selected is not card or page >= len(card[1]):
                return b"\x01"
            return b"\0" + card[1][page:page + 16].ljust(16, b"\0")
        return b""

    def serve(self, fd, port):
        held = b""
        while self.fd == fd:
            try:
                held += os.read(fd, 512)
            except OSError:
                break
            while (at := held.find(b"\0\xff")) >= 0 and len(held) >= at + 4:
                size = held[at + 2]
                if len(held) < at + 6 + size:
                    break
                # The frontend locks the port, and a real one's lock goes with
                # it; this one is held open here, and would stay locked.
                try:
                    fcntl.ioctl(port, termios.TIOCNXCL)
                except OSError:
                    break   # the frontend has gone, and its end of the port with it
                body, held = held[at + 4:at + 4 + size], held[at + 6 + size:]
                if len(body) < 2:
                    continue
                say = b"\xd5" + bytes([body[1] + 1]) + self.answer(body)
                frame = (b"\0\0\xff" + bytes([len(say), -len(say) & 255]) + say
                         + bytes([-sum(say) & 255, 0]))
                try:
                    os.write(fd, b"\0\0\xff\0\xff\0" + frame)
                except OSError:
                    break
        os.close(port)


def main():
    if len(sys.argv) != 2 or sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    reader = Reader(sys.argv[1])
    reader.plug()
    try:
        for line in sys.stdin:
            word, _, rest = line.strip().partition(" ")
            if word == "on" and rest:
                reader.put(rest)
            elif word == "off":
                reader.card = None
            elif word == "out":
                reader.pull()
            elif word == "in":
                reader.plug()
            elif word == "wait":
                time.sleep(float(rest))
            elif word == "quit":
                break
            elif word:
                print("on <number or link>, on blank, off, out, in, wait <seconds>, quit")
    except KeyboardInterrupt:
        pass
    reader.pull()


if __name__ == "__main__":
    main()
