// Example for M5Stack Core Basic (node type m5core_basic)
// - display shows battery level, charging state and button press counters
// - button A: high beep, B: middle beep, C: low beep
// - buttons are also published: <node>/button_a, ...
// - battery: <node>/sleep_mgr/battery, .../battery/charging
// For the Fire (leds, imu) see examples/m5core_fire/basic-with-screen

m5stickc_display(console, 2, 1);            // font 2, rotation 1 (landscape)

int count_a = 0, count_b = 0, count_c = 0;

input(button_a, BUTTON_A, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_a++;
            M5.Speaker.tone(2000, 200);
        }
        return true;
    });

input(button_b, BUTTON_B, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_b++;
            M5.Speaker.tone(1000, 200);
        }
        return true;
    });

input(button_c, BUTTON_C, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_c++;
            M5.Speaker.tone(500, 200);
        }
        return true;
    });

void show_status(int id) {
    Ustring line;
    IN(console).clear();
    IN(console).println("M5Stack Basic");
    // values of the automatic sleep manager: battery (%), charging
    line.printf("bat %s%% charging %s", IN(sleep_mgr).value(1).as_cstr(),
        IN(sleep_mgr).value(3).as_cstr());
    IN(console).println(line);
    line.printf("A:%d B:%d C:%d", count_a, count_b, count_c);
    IN(console).println(line);
    do_later(500, id, show_status);
}

void start() {
    M5.Speaker.setVolume(128);
    do_later(1000, 4713, show_status);
}
