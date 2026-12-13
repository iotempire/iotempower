from textual.widgets import  Button
from textual.containers import VerticalScroll
from textual.app import ComposeResult

class AdvancedMenu(VerticalScroll):
    def compose(self) -> ComposeResult:
        yield Button("Adopt (A)", id="adopt")
        yield Button("Wifi Network Setup (C)", id="wifi")
        yield Button("Web starter (W)", id="web_starter")
        yield Button("AP Configurator (G)", id="ap_configurator")
        yield Button("Classic (Node.js) menu (J)", id="classic")
        yield Button("Pre-Flash Wemos D1 Mini (P)", id="wemos")
        yield Button("Initialize Serial (I)", id="initialize")
        yield Button("Upgrade (U)", id="upgrade")
        yield Button("Create New System (Y)", id="new_system_template")
        yield Button("Shell Escape (S)" ,id="shell_escape")
        yield Button("Shutdown/Poweroff (O)", id="shutdown")
        yield Button("Back (B)", id="back")
