// Example for M5Stack Core Fire (node type m5core_fire)
// - display shows IMU acceleration/gyro/temperature, battery level,
//   charging state and button press counters
// - button A: high beep + led bars red, B: middle beep + green,
//   C: low beep + leds off (leds are blue after start)
// - imu values are also published: <node>/imu/gyro, <node>/imu/acc, ...
// - leds can be set via mqtt: <node>/leds/set, e.g. "red" or "0 0 40"
// - battery: <node>/sleep_mgr/battery, .../battery/charging

m5stickc_display(console, 2, 1);            // font 2, rotation 1 (landscape)
m5stickc_imu(imu, true, true, false, true); // gyro, acc, no ypr, temp
// 10 SK6812 leds in the two side bars, use RMT (I2S0 is used by the speaker)
rgb_strip_bus(leds, RGBLEDS_COUNT, F_GRB, NeoEsp32Rmt0Ws2812xMethod, RGBLEDS);

int count_a = 0, count_b = 0, count_c = 0;

input(button_a, BUTTON_A, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_a++;
            M5.Speaker.tone(2000, 200);
            IN(leds).set_color(ICRGB(40, 0, 0));
        }
        return true;
    });

input(button_b, BUTTON_B, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_b++;
            M5.Speaker.tone(1000, 200);
            IN(leds).set_color(ICRGB(0, 40, 0));
        }
        return true;
    });

input(button_c, BUTTON_C, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_c++;
            M5.Speaker.tone(500, 200);
            IN(leds).set_color(ICRGB(0, 0, 0));
        }
        return true;
    });

void show_status(int id) {
    Ustring line;
    IN(console).clear();
    IN(console).println("M5Stack Fire");
    line.printf("acc %s", IN(imu).value(1).as_cstr());
    IN(console).println(line);
    line.printf("gyr %s", IN(imu).value(0).as_cstr());
    IN(console).println(line);
    line.printf("imu temp %s C", IN(imu).value(2).as_cstr());
    IN(console).println(line);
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
    // rgb_strip_bus switches all leds off when it starts -> set color later
    do_later(1500, [] { IN(leds).set_color(ICRGB(0, 0, 40)); });
    do_later(1000, 4713, show_status);
}
