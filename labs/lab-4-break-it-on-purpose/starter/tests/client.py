"""client.py - talk to zonectl's line protocol from Python."""
import socket
import time


class DeviceError(Exception):
    """Anything that went wrong talking to the device, with a readable reason."""


class Device:
    def __init__(self, host: str, port: int, timeout: float = 2.0):
        self.timeout = timeout
        self._buf = b""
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
        """Return the next reply line. Never blocks longer than the timeout."""
        timeout = self.timeout if timeout is None else timeout
        deadline = time.monotonic() + timeout
        while b"\n" not in self._buf:
            left = deadline - time.monotonic()
            if left <= 0:
                raise DeviceError(f"no reply within {timeout:.1f} s")
            self._sock.settimeout(left)
            try:
                chunk = self._sock.recv(256)
            except socket.timeout:
                raise DeviceError(f"no reply within {timeout:.1f} s") from None
            except OSError as e:
                raise DeviceError(f"connection error: {e}") from None
            if not chunk:
                raise DeviceError("the device closed the connection")
            self._buf += chunk
        line, _, self._buf = self._buf.partition(b"\n")
        return line.decode(errors="replace").rstrip("\r")

    def command(self, line, timeout: float | None = None) -> str:
        self.send(line)
        return self.read_line(timeout)

    def close(self) -> None:
        self._sock.close()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
