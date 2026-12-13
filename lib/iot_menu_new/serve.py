import os
import sys

from textual_serve.server import Server


class GatewayServer(Server):
    """Serve the menu so it works both directly and behind the Caddy /menu prefix.

    textual-serve builds the websocket and static URLs from ``public_url``.
    Derive it from the proxied request so the browser gets the scheme, host,
    and prefix it actually used instead of a hardcoded address.
    """

    async def handle_index(self, request):
        proto = request.headers.get("X-Forwarded-Proto", request.scheme)
        host = request.headers.get(
            "X-Forwarded-Host", request.headers.get("Host", "localhost")
        )
        prefix = request.headers.get("X-Forwarded-Prefix", "").rstrip("/")
        self.public_url = f"{proto}://{host}{prefix}"
        return await super().handle_index(request)


def main():
    host = os.environ.get("IOTEMPOWER_MENU_HOST", "localhost")
    port = int(os.environ.get("IOTEMPOWER_MENU_PORT", "8000"))
    # The app runs with the same interpreter (the venv) that runs this server.
    server = GatewayServer(
        f"{sys.executable} -m app",
        host=host,
        port=port,
        title="IoTempower menu",
    )
    server.serve()


if __name__ == "__main__":
    main()
