from textual.widgets import  Button
from textual.containers import VerticalScroll
from textual.app import ComposeResult

class BasicMenu(VerticalScroll):
    def compose(self) -> ComposeResult:
        yield Button("Deploy (D)", id="deploy")
        yield Button("Create New Folder (N)",id="folder")
        yield Button("Advanced (V)", id="advanced")
        yield Button("MQTT (M)", id="mqtt_menu")
        yield Button("Exit (X)", id="exit")
