# Installation test
packages = [
    #    {"name": "virtualenv", "package_manager": "binary", "module": "general"}, # can't be tested this way on modern python envs
    {"name": "git", "package_manager": "binary", "module": "general"},
    {"name": "jq", "package_manager": "binary", "module": "general"},
    {"name": "make", "package_manager": "binary", "module": "general"},
    {"name": "curl", "package_manager": "binary", "module": "general"},
    {"name": "mosquitto_sub", "package_manager": "binary", "module": "general"},
    {"name": "mosquitto_pub", "package_manager": "binary", "module": "general"},
    {"name": "node", "package_manager": "binary", "module": "general"},  # TODO: check min version
    #    {"name": "haveged", "package_manager": "binary", "module": "general"}, # not needed on termux, macos
    #    {"name": "python3-dev", "package_manager": "binary", "module": "general"}, # FIXME: could be queried with query script
    {"name": "terminal-kit", "package_manager": "npm", "module": "general"},
    {"name": "platformio", "package_manager": "binary", "module": "comp_env"},
    {"name": "node-red", "package_manager": "npm", "module": "node_red"},
    {"name": "@flowfuse/node-red-dashboard", "package_manager": "npm", "module": "node_red"},
    #    {"name": "debian-keyring", "package_manager": "binary", "module": "caddy"},
    #    {"name": "apt-transport-https", "package_manager": "binary", "module": "caddy"},
    #    {"name": "debian-archive-keyring", "package_manager": "binary", "module": "caddy"},
    {"name": "caddy", "package_manager": "binary", "module": "caddy"},  # TODO: also better chek min version here
    {"name": "mosquitto", "package_manager": "binary", "module": "mosquitto"},
]

# Compilation test
boards = [
    "esp8266", # test generic boards first
    "esp32", # other generic board
    "wemos_d1_mini", # our favorite esp8266 board
    "esp32minikit", # our favorite esp32 board
    "lolin_s2_mini",
    "esp32_c3_devkitm_1",
    "esp32_c6_devkitm_1",
    "m5stickc",
    "m5stickc_plus",
    "m5stickc_plus2",
    "m5sticks3",
    "m5atoms3_lite",
    "m5nanoc6",
    "m5core_basic",
    "m5core_fire",
    "wroom_02",
    "nodemcu", # identical to wemos_d1_mini - TODO: do we really need to test it?
    "sonoff",
    "olimex",
    "esp-m",
    "sonoff_pow",
]
devices = [
    {"device_name": "input", "example_syntax": 'input(lower, IOT_TEST_INPUT, "released", "pressed");'},
    {"device_name": "output", "example_syntax": 'led(yellow, IOT_TEST_OUTPUT, "turn on", "turn off");'},
    {"device_name": "analog", "example_syntax": "analog(example_name);"},
    {"device_name": "bmp180", "example_syntax": "bmp180(example_name);"},
    {"device_name": "bmp280", "example_syntax": "bmp280(example_name);"},
    {"device_name": "dallas", "example_syntax": "dallas(example_name, IOT_TEST_DIGITAL);"},
    {"device_name": "gyro6050", "example_syntax": "gyro6050(example_name);"},
    {"device_name": "gyro9250", "example_syntax": "gyro9250(example_name);"},
    {"device_name": "gesture_apds9960", "example_syntax": "gesture_apds9960(example_name);"},
    {"device_name": "sgp30", "example_syntax": "sgp30(example_name);"},
    {"device_name": "scd4x", "example_syntax": "scd4x(example_name, 5.0, 60, 101300);"},
    {"device_name": "edge_counter", "example_syntax": "edge_counter(example_name, IOT_TEST_DIGITAL);"},
    {"device_name": "dht", "example_syntax": "dht(example_name, IOT_TEST_DIGITAL);"},
    {"device_name": "ds18b20", "example_syntax": "ds18b20(example_name, IOT_TEST_DIGITAL);"},
    {"device_name": "servo", "example_syntax": "servo(example_name, IOT_TEST_DIGITAL, 800);"},
    {"device_name": "melody", "example_syntax": "melody(example_name, IOT_TEST_DIGITAL);"},
    {"device_name": "virtual", "example_syntax": "virtual(example_name);"},
    {"device_name": "acoustic_distance", "example_syntax": "hcsr04(distance, IOT_TEST_DIGITAL, IOT_TEST_DIGITAL_2);"},
    {"device_name": "laser_distance", "example_syntax": "vl53l0x(example_name);"},
    {
        "device_name": "weight_sensor",
        "example_syntax": "hx711(example_name, IOT_TEST_DIGITAL, IOT_TEST_DIGITAL_2, 419.0, true);",
    },
    {"device_name": "light_sensor_1", "example_syntax": "bh1750(example_name);"},
    {"device_name": "light_sensor_2", "example_syntax": "tsl2561(example_name);"},
    {"device_name": "capacity_touch", "example_syntax": "mpr121(example_name);"},
    {"device_name": "sleep_mgr", "example_syntax": "sleep_mgr(example_name);"},
    {"device_name": "rgb_strip", "example_syntax": "rgb_strip(example_name, 7, WS2812B, IOT_TEST_DIGITAL, GRB);"},
    {"device_name": "rgb_strip_bus", "example_syntax": "rgb_strip_bus(example_name, 7, F_GRB, IOT_TEST_NEOPIXEL_CONTROL_METHOD, IOT_TEST_NEOPIXEL_TESTPIN);"},
    {"device_name": "serial_text", "example_syntax": "serial_text(example_name, IOT_TEST_DIGITAL, IOT_TEST_DIGITAL_2);"},
    {"device_name": "serial_hex", "example_syntax": "serial_hex(example_name, IOT_TEST_DIGITAL, IOT_TEST_DIGITAL_2);"},
    {"device_name": "soil_7in1", "example_syntax": "soil_7in1(example_name, IOT_TEST_DIGITAL, IOT_TEST_DIGITAL_2);"},
    {"device_name": "gmp343", "example_syntax": "gmp343(example_name, IOT_TEST_DIGITAL, IOT_TEST_DIGITAL_2);"},
]

isolated_combinations_to_test = [
    (board, device["device_name"], device["example_syntax"]) for device in devices for board in boards
]
# This additional tests are for the devices which are not supported by all devices
isolated_combinations_to_test += [
    (board, "rfid", "mfrc522(example_name);")
    for board in ["wemos_d1_mini", "nodemcu", "wroom_02", "esp32", "esp32minikit"]
]
isolated_combinations_to_test += [("wemos_d1_mini", "rgb_single", "rgb_single(r0, D6, D5, D0, true);")] # TODO: this should not be isolated and work on all devices that have at least 3 IOs (or one on board like the cheap yellow display)
isolated_combinations_to_test += [
    (board, "rgb_onboard", "rgb_onboard(example_name);")
    for board in ["m5nanoc6", "m5atoms3_lite"]
]
isolated_combinations_to_test += [
    (
        board,
        "i2s_player",
        "i2s_tone(source, 440);\ni2s_player(example_name, IOT_TEST_DIGITAL, IOT_TEST_DIGITAL_2, IOT_TEST_NEOPIXEL_TESTPIN);",
    )
    for board in ["esp32minikit", "m5sticks3"]
]
isolated_combinations_to_test += [
    (
        board,
        "sd_audio",
        "sd_card(sd, 2, 4, 6, 8);\nsd_audio(example_name, IN(sd));",
    )
    for board in ["esp32minikit", "m5sticks3"]
]

# Configuration for deployment test & hardware test
gateway_host = "iotgateway"
default_username = "iot"
mqtt_listen_period = 15  # in seconds
local_bind_mqtt_port = 1884
private_key_file_path = "~/.ssh/id_rsa"
nodes_folder_path = "/home/iot/iot-systems/demo01"
tested_node_name = "tested_node"
tester_node_name = "tester_node"
# Data for deployment test
# Please refer to documentation for getting this address.
deploy_device_address = "/dev/serial/by-path/platform-fd500000.pcie-pci-0000:01:00.0-usb-0:1.1:1.0-port0"
cases_for_deployment: list[tuple[str, list[str], list[tuple[str, str]]]] = [
    # Example:
    # (
    #     "device_name",
    #     ["example_syntax_line1", "example_syntax_lineN"],
    #     [("{mqtt_topic_name1}", "{default_message1}"), ("{mqtt_topic_nameN}", "{default_messageN}")],
    # ),
    ("Wemos D1 Mini", ['led(led, LED_BUILTIN, "off", "on");'], [("testing-node/led", "on")]),
    ("Wemos D1 Mini", ['input(button, D3, "released", "pressed");'], [("testing-node/button", "released")]),
    (
        "Wemos D1 Mini",
        ['led(led, LED_BUILTIN, "off", "on");', 'input(button, D3, "released", "pressed");'],
        [("testing-node/led", "on"), ("testing-node/button", "released")],
    ),
]

# Data for hardware test
# Please refer to documentation for getting this address.
tester_device_address = "/dev/serial/by-path/platform-fd500000.pcie-pci-0000:01:00.0-usb-0:1.1:1.0-port0"
tested_device_address = "/dev/serial/by-path/platform-fd500000.pcie-pci-0000:01:00.0-usb-0:1.2:1.0-port0"
cases_for_hardware = [
    # Example:
    # (
    #     ("tested_device_name", "tester_device_name"),
    #     (
    #         ["example_syntax_tested_line1", "example_syntax_tested_lineN"],
    #         ["example_syntax_tester_line2", "example_syntax_tester_lineN"],
    #     ),
    #     (
    #         [
    #             ("mqtt_topic_tested1_name", "mqtt_tested1_initial_state_message"),
    #             ("mqtt_topic_testedN_name", "mqtt_testedN_initial_state_message"),
    #         ],
    #         [
    #             ("mqtt_topic_tester1_name", "mqtt_tester1_command"),
    #             ("mqtt_topic_testerN_name", "mqtt_testerN_command"),
    #         ],
    #         [
    #             ("mqtt_topic_tested1_name", "mqtt_tested1_message"),
    #             ("mqtt_topic_testedN_name", "mqtt_testedN_message"),
    #         ],
    #     ),
    # ),
    (
        ("Wemos D1 Mini", "Wemos D1 Mini"),
        (
            ['input(input_tested, D2, "high input", "low input");'],
            ['output(output_tester, D5, "on", "off");'],
        ),
        (
            [("hardware-testing/tested_node/input_tested", "low input")],
            [("hardware-testing/tester_node/output_tester/set", "on")],
            [("hardware-testing/tested_node/input_tested", "high input")],
        ),
    )
]
