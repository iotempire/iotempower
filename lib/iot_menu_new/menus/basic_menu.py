from textual.widgets import  Button
from textual.containers import VerticalScroll
from textual.app import ComposeResult

class BasicMenu(VerticalScroll):
    def compose(self) -> ComposeResult:
        yield Button("Deploy (D)", id="deploy")
        yield Button("Adopt (A)", id="adopt")
        yield Button("Wifi Network Setup (C)", id="wifi")
        yield Button("Create New Folder (N)",id="folder")
        yield Button("Advanced (V)", id="advanced")
        yield Button("MQTT (M)", id="mqtt_menu")
        yield Button("Web starter (W)",id="web_starter")
        yield Button("AP Configurator (P)", id="ap_configurator")
        yield Button("Classic (Node.js) menu (J)", id="classic")
        yield Button("Exit (X)", id="exit")