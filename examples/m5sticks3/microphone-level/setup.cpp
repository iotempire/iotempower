// Microphone level example for M5StickS3 (node type m5sticks3)
//
// WARNING: this is only a display demo. It polls M5.Mic directly instead of
// using a recording device and does not stream audio. Do not copy it as the
// pattern for microphone work.
// TODO: add a real recording/streaming device (or extend m5stickc_mic)
// and rewrite this example on top of it. See TODO.md.
//
// Records directly via M5.Mic (same calls as the m5stickc_mic driver) and
// shows the sound level (peak of the last 32ms) as number and bar.
// To stream the audio via mqtt instead, use the driver: m5stickc_mic(mic);

m5stickc_display(console, 2, 1); // font 2, landscape

const int MIC_SAMPLES = 512;     // 32ms at 16kHz
int16_t mic_buffer[MIC_SAMPLES];
bool mic_started_recording = false;
int mic_peak = 0;     // peak of the last finished recording
int mic_peak_max = 0; // highest peak since start

void mic_poll(int id) {
    if(!M5.Mic.isRecording()) {
        if(mic_started_recording) { // recording finished -> evaluate
            int peak = 0;
            for(int i = 0; i < MIC_SAMPLES; i++) {
                int v = abs(mic_buffer[i]);
                if(v > peak) peak = v;
            }
            mic_peak = peak;
            if(peak > mic_peak_max) mic_peak_max = peak;
        }
        mic_started_recording = M5.Mic.record(mic_buffer, MIC_SAMPLES, 16000);
    }
    do_later(20, id, mic_poll);
}

void show_level(int id) {
    Ustring line;
    IN(console).clear();
    IN(console).println("M5StickS3 mic");
    line.printf("peak %5d", mic_peak);
    IN(console).println(line);
    line.printf("max  %5d", mic_peak_max);
    IN(console).println(line);
    // bar: 18 chars for full scale (32767), logarithmic would be nicer,
    // but linear with gain 4 is enough to see speech/claps
    int bars = mic_peak * 4 * 18 / 32767;
    if(bars > 18) bars = 18;
    char bar[19];
    for(int i = 0; i < 18; i++) bar[i] = i < bars ? '#' : '.';
    bar[18] = 0;
    IN(console).println(bar);
    do_later(200, id, show_level);
}

void start() {
    M5.Speaker.end(); // speaker and mic share the audio codec (ES8311)
    auto cfg = M5.Mic.config();
    cfg.sample_rate = 16000;
    M5.Mic.config(cfg);
    M5.Mic.begin();
    do_later(500, 4714, mic_poll);
    do_later(500, 4715, show_level);
}
