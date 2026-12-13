from textual.widgets import Button
from textual.containers import VerticalScroll
from textual.app import ComposeResult

class WifiMenu(VerticalScroll):
    def compose(self) -> ComposeResult:
        yield Button("Wifi system credentials setup - system.conf file (W)", id="wifi_conf")
        yield Button("Wifi network initial setup - OpenWRT router (R)", id="openwrt")
        yield Button("Update Wifi Credentials on OpenWRT router (U)", id="wifi_update")
        yield Button("Set-up wifi gateway on the Raspberry Pi (P)", id="wifi_gateway")
        yield Button("Back (B)", id="back")