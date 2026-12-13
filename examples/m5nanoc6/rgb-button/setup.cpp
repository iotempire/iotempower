// Example for M5Stack NanoC6 (node type m5nanoc6)
// - the onboard WS2812 rgb led (G20) cycles through colors every second,
//   it can also be set via mqtt: <node>/rgb/rgb/set red (or rrggbb, r,g,b)
// - the button (G9) toggles the blue led (G7): <node>/button, <node>/blue

led(blue, ONBOARDLED).off();
rgb_onboard(rgb); // also switches on the power of the rgb led (G19)

input(button, BUTTON, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            IN(blue).toggle();
        }
        return true;
    });

const char* colors[] = {"red", "green", "blue", "yellow", "cyan", "magenta", "white"};
int color_index = 0;

void cycle_color(int id) {
    IN(rgb).set_colorstr(colors[color_index]);
    color_index = (color_index + 1) % 7;
    do_later(1000, id, cycle_color);
}

void start() {
    do_later(1000, 4711, cycle_color);
}
