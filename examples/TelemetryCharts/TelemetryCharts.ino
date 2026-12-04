#include <Kroma.h>

// Circular buffer for the last 20 temperature samples (zero heap allocation)
kroma::Sparkline<20> tempHistory;

void setup() {
    Serial.begin(115200);
    while (!Serial) {
        delay(10);
    }

    KROMA_SEP("KROMA v1.1 - TELEMETRY & SPARKLINES");

    // 1. Instant state overview using color-coded progress bars
    KROMA_BAR("BATT", "Main Cell  ", 4.12f, 4.20f);
    KROMA_BAR("BATT", "Backup Cell", 2.45f, 4.20f);
    KROMA_BAR("BATT", "RTC Battery", 1.15f, 4.20f);

    // 2. Populate initial temperature history (e.g., from a DS18B20 sensor)
    float initialSamples[] = {
        21.4f, 21.6f, 22.1f, 22.5f, 23.0f,
        23.8f, 24.4f, 24.9f, 24.5f, 23.9f
    };

    for (float sample : initialSamples) {
        tempHistory.push(sample);
    }

    KROMA_SPARK("TEMP", "DS18B20", tempHistory);
}

void loop() {
    // Every 1500 ms, push a new sample and render a live sparkline chart + progress bar
    KROMA_EVERY(1500, {
        // Simulate slight temperature fluctuations around 23.5 °C
        float noise = (random(-15, 18)) / 10.0f;
        float currentTemp = 23.5f + noise;
        tempHistory.push(currentTemp);

        KROMA_SPARK("TEMP", "DS18B20", tempHistory);

        // Simulate Wi-Fi RSSI mapped to signal quality percentage (0 - 100%)
        float signalQuality = static_cast<float>(random(30, 98));
        KROMA_BAR("WIFI", "Signal ", signalQuality, 100.0f);
    });
}