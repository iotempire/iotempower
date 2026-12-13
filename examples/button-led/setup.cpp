// Press the button to toggle the onboard LED.
// The button connects D3 to GND; the internal pull-up keeps it high when open.
output(led, ONBOARDLED, "off", "on").set("off");

input(button, D3, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            IN(led).toggle();
        }
        return true;
    });
