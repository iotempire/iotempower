import sys

from textual_serve.server import Server

# Run the app with the same interpreter that runs this server, so the
# Textual app inherits the venv and its dependencies.
server = Server(f"{sys.executable} -m app")
server.serve()
