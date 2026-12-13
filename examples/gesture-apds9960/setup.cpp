// APDS-9960 proximity and gesture sensor (I2C, address 0x39).
// Publishes proximity to <node>/gesture/proximity and gestures to
// <node>/gesture/gesture (up, down, left, right, near, far, none).
// Add the color channel with gesture_apds9960(gesture, true, true, true).
gesture_apds9960(gesture);
