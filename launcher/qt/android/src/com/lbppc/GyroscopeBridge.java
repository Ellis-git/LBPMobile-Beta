package com.lbppc;

import android.content.Context;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.os.SystemClock;

/** Small sensor bridge for the launcher's live gyroscope cube preview. */
public final class GyroscopeBridge implements SensorEventListener {
    private static GyroscopeBridge instance;
    private SensorManager manager;
    private Sensor sensor;
    private volatile float pitch;
    private volatile float roll;
    private volatile boolean available;
    private long lastTimestamp;

    public static synchronized void start(Context context) {
        if (instance == null) instance = new GyroscopeBridge();
        instance.begin(context.getApplicationContext());
    }

    private void begin(Context context) {
        if (manager == null) manager = (SensorManager) context.getSystemService(Context.SENSOR_SERVICE);
        sensor = manager == null ? null : manager.getDefaultSensor(Sensor.TYPE_GYROSCOPE);
        available = sensor != null;
        lastTimestamp = 0;
        pitch = roll = 0;
        if (sensor != null) manager.registerListener(this, sensor, SensorManager.SENSOR_DELAY_GAME);
    }

    public static synchronized void stop() {
        if (instance != null && instance.manager != null) instance.manager.unregisterListener(instance);
    }

    public static boolean available() { return instance != null && instance.available; }
    public static float pitch() { return instance == null ? 0 : instance.pitch; }
    public static float roll() { return instance == null ? 0 : instance.roll; }

    @Override public void onSensorChanged(SensorEvent event) {
        if (lastTimestamp != 0) {
            float dt = (event.timestamp - lastTimestamp) * 1.0e-9f;
            if (dt > 0 && dt < 0.2f) {
                // Integrate phone rotation around the two screen-facing axes, in degrees.
                pitch = wrap(pitch + (float) Math.toDegrees(event.values[0] * dt));
                roll = wrap(roll - (float) Math.toDegrees(event.values[1] * dt));
            }
        }
        lastTimestamp = event.timestamp;
    }

    private static float wrap(float angle) {
        while (angle > 180) angle -= 360;
        while (angle < -180) angle += 360;
        return angle;
    }

    @Override public void onAccuracyChanged(Sensor sensor, int accuracy) { }
}
