// Example for M5Stack AtomS3 Lite (node type m5atoms3_lite)
// - the onboard WS2812 rgb led (G35) cycles through colors every second,
//   it can also be set via mqtt: <node>/rgb/rgb/set red (or rrggbb, r,g,b)
// - the big button (G41) pauses/resumes the color cycling: <node>/button

rgb_onboard(rgb);

bool cycling = true;

input(button, BUTTON, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            cycling = !cycling;
        }
        return true;
    });

const char* colors[] = {"red", "green", "blue", "yellow", "cyan", "magenta", "white"};
int color_index = 0;

void cycle_color(int id) {
    if(cycling) {
        IN(rgb).set_colorstr(colors[color_index]);
        color_index = (color_index + 1) % 7;
    }
    do_later(1000, id, cycle_color);
}

void start() {
    do_later(1000, 4711, cycle_color);
}
