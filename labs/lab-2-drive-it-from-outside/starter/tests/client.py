"""client.py - talk to zonectl's line protocol from Python.

LAB 2: finish read_line(). The rule: it must NEVER block longer than its
timeout, and every failure raises DeviceError with a sentence saying what
happened ("no reply within 2.0 s", "the device closed the connection").
"""
import socket
import time


class DeviceError(Exception):
    """Anything that went wrong talking to the device, with a readable reason."""


class Device:
    def __init__(self, host: str, port: int, timeout: float = 2.0):
        self.timeout = timeout
        self._buf = b""                    # bytes received but not yet returned as a line
        try:
            self._sock = socket.create_connection((host, port), timeout=timeout)
        except OSError as e:
            raise DeviceError(f"cannot connect to {host}:{port}: {e}") from None

    def send(self, line) -> None:
        """Send one line. str gets a newline added; bytes are sent exactly as given."""
        data = line.encode() + b"\n" if isinstance(line, str) else line
        try:
            self._sock.sendall(data)
        except OSError as e:
            raise DeviceError(f"send failed: {e}") from None

    def read_line(self, timeout: float | None = None) -> str:
        """Return the next reply line, without its newline.

        TODO: recv() into self._buf until it holds a b"\\n", but never past the
        deadline. One reply may arrive in several chunks, and one chunk may
        hold several replies: keep what's left over in self._buf.
        """
        raise NotImplementedError

    def command(self, line, timeout: float | None = None) -> str:
        self.send(line)
        return self.read_line(timeout)

    def close(self) -> None:
        self._sock.close()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
