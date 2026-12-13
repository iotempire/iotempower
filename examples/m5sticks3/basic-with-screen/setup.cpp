// Example for M5StickS3 (node type m5sticks3)
// - display (landscape) shows IMU acceleration/gyro/temperature, battery
//   level, charging/usb state and button press counters
// - button A (front): high beep, button B (side): low beep
// - imu values are also published: <node>/imu/gyro, <node>/imu/acc, ...
// - battery: <node>/sleep_mgr/battery, .../battery/charging, .../battery/usb

m5stickc_display(console, 2, 1);           // font 2, rotation 1 (landscape)
m5stickc_imu(imu, true, true, false, true); // gyro, acc, no ypr, temp

// Attention: "tone" is also the name of an iotempower device. The device
// detector matches the bare identifier, and the generated #define tone(...)
// also rewrites the global tone() from ESP32Tone.h (issue #242). Until the
// device command is renamed, keep the speaker call inside a macro.
// TODO: remove this workaround when #242 is fixed; see TODO.md.
#define BEEP(freq, ms) M5.Speaker.tone(freq, ms)

int count_a = 0;
int count_b = 0;

input(button_a, BUTTON_A, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_a++;
            BEEP(2000, 200);
        }
        return true;
    });

input(button_b, BUTTON_B, "released", "pressed")
    .debounce(3)
    .on_change([] (Device& dev) {
        if(dev.is("pressed")) {
            count_b++;
            BEEP(1000, 200);
        }
        return true;
    });

void show_status(int id) {
    Ustring line;
    IN(console).clear();
    IN(console).println("M5StickS3");
    line.printf("acc %s", IN(imu).value(1).as_cstr());
    IN(console).println(line);
    line.printf("gyr %s", IN(imu).value(0).as_cstr());
    IN(console).println(line);
    line.printf("imu temp %s C", IN(imu).value(2).as_cstr());
    IN(console).println(line);
    // values of the automatic sleep manager: battery (%), charging, usb
    line.printf("bat %s%% c:%s u:%s", IN(sleep_mgr).value(1).as_cstr(),
        IN(sleep_mgr).value(3).as_cstr(), IN(sleep_mgr).value(4).as_cstr());
    IN(console).println(line);
    line.printf("A:%d  B:%d", count_a, count_b);
    IN(console).println(line);
    do_later(500, id, show_status);
}

void start() {
    M5.Speaker.setVolume(128);
    do_later(1000, 4713, show_status);
}
