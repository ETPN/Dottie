#include <unity.h>

#include <cmath>
#include <cstdint>

#include "BeatDetector.h"
#include "ChimeDetector.h"
#include "ImuFilter.h"
#include "SensorSnapshot.h"
#include "SimulatorOverride.h"

void setUp() {}
void tearDown() {}

namespace {
constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;

void fillSquareWave(uint16_t* buf, size_t count, uint16_t center, int16_t amp) {
    for (size_t i = 0; i < count; ++i) {
        int32_t val = static_cast<int32_t>(center) + ((i % 2 == 0) ? amp : -amp);
        if (val < 0) val = 0;
        if (val > 4095) val = 4095;
        buf[i] = static_cast<uint16_t>(val);
    }
}
}  // namespace

void test_imu_tilted_calibration_zeroes_rest_and_detects_braking() {
    ImuFilter filter;
    const float angle = 25.0f * kDegToRad;
    const float sinA = std::sin(angle);
    const float cosA = std::cos(angle);

    filter.calibrate(sinA, 0.0f, cosA);

    ImuReading rest{};
    for (int i = 0; i < 10; ++i) {
        rest = filter.update(sinA, 0.0f, cosA, false, false);
    }
    TEST_ASSERT_TRUE(std::fabs(rest.lonG) < 0.03f);
    TEST_ASSERT_TRUE(std::fabs(rest.latG) < 0.03f);
    TEST_ASSERT_TRUE(std::fabs(rest.vertG) < 0.03f);

    // -0.6g braking impulse purely along horizontal forward
    const float brakeX = sinA - 0.6f * cosA;
    const float brakeY = 0.0f;
    const float brakeZ = cosA + 0.6f * sinA;

    ImuReading brake{};
    for (int i = 0; i < 8; ++i) {
        brake = filter.update(brakeX, brakeY, brakeZ, false, false);
    }
    TEST_ASSERT_TRUE(brake.lonG < -0.45f);
    TEST_ASSERT_TRUE(std::fabs(brake.latG) < 0.03f);
    TEST_ASSERT_TRUE(std::fabs(brake.vertG) < 0.03f);
}

void test_imu_axis_flip_inverts_sign() {
    ImuFilter normalFilter;
    ImuFilter flippedFilter;
    normalFilter.setCalibration(0.0f, 0.0f, 1.0f);
    flippedFilter.setCalibration(0.0f, 0.0f, 1.0f);

    const ImuReading normal = normalFilter.update(0.5f, -0.3f, 1.0f, false, false, 1.0f);
    const ImuReading flipped = flippedFilter.update(0.5f, -0.3f, 1.0f, true, true, 1.0f);

    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -normal.lonG, flipped.lonG);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, -normal.latG, flipped.latG);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, normal.vertG, flipped.vertG);
}

void test_beat_detector_ignores_floating_noise_and_detects_beats() {
    BeatDetector detector;
    uint16_t samples[64]{};
    uint32_t nowMs = 1000;

    fillSquareWave(samples, 64, 2048, 12);
    for (int i = 0; i < 10; ++i) {
        const BeatResult res = detector.processBlock(samples, 64, 1.0f, nowMs);
        TEST_ASSERT_FALSE(res.beat);
        TEST_ASSERT_FALSE(res.musicActive);
        nowMs += 50;
    }

    bool sawBeat = false;
    bool sawMusicActive = false;
    for (int cycle = 0; cycle < 6; ++cycle) {
        fillSquareWave(samples, 64, 2048, 450);
        const BeatResult loud = detector.processBlock(samples, 64, 1.0f, nowMs);
        if (loud.beat) {
            sawBeat = true;
        }
        if (loud.musicActive) {
            sawMusicActive = true;
        }
        nowMs += 125;

        fillSquareWave(samples, 64, 2048, 60);
        const BeatResult quiet = detector.processBlock(samples, 64, 1.0f, nowMs);
        TEST_ASSERT_FALSE(quiet.beat);
        nowMs += 125;
    }

    TEST_ASSERT_TRUE(sawBeat);
    TEST_ASSERT_TRUE(sawMusicActive);

    // Refractory window (220 ms): another loud block 50 ms after a beat must not trigger
    fillSquareWave(samples, 64, 2048, 450);
    const BeatResult beat1 = detector.processBlock(samples, 64, 1.0f, nowMs + 300);
    TEST_ASSERT_TRUE(beat1.beat);
    const BeatResult withinRefractory = detector.processBlock(samples, 64, 1.0f, nowMs + 350);
    TEST_ASSERT_FALSE(withinRefractory.beat);
    TEST_ASSERT_TRUE(withinRefractory.musicActive);

    // Music hold expires after 2500 ms
    fillSquareWave(samples, 64, 2048, 12);
    const BeatResult expired = detector.processBlock(samples, 64, 1.0f, nowMs + 300 + 2600);
    TEST_ASSERT_FALSE(expired.beat);
    TEST_ASSERT_FALSE(expired.musicActive);
}

void test_simulator_override_expires_and_handles_rollover() {
    SimulatorOverride sim;
    sim.triggerBrake(0xFFFFFF00u, 500);

    SensorSnapshot activeSnap{};
    sim.apply(activeSnap, 0xFFFFFFF0u);
    TEST_ASSERT_TRUE(activeSnap.simActive);
    TEST_ASSERT_TRUE(activeSnap.lonG <= -0.7f);

    SensorSnapshot expiredSnap{};
    sim.apply(expiredSnap, 0x00000200u);
    TEST_ASSERT_FALSE(expiredSnap.simActive);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, expiredSnap.lonG);
}

void test_simulator_override_modes_and_clear() {
    SimulatorOverride sim;
    sim.triggerAccel(100, 1000);
    sim.triggerDance(100, 2000);
    sim.setSpeedKmh(115.0f, 100, 3000);

    SensorSnapshot snap{};
    sim.apply(snap, 200);
    TEST_ASSERT_TRUE(snap.simActive);
    TEST_ASSERT_TRUE(snap.lonG >= 0.6f);
    TEST_ASSERT_TRUE(snap.musicActive);
    TEST_ASSERT_TRUE(snap.gpsFix);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 115.0f, snap.speedKmh);

    sim.clearReactions();
    SensorSnapshot afterReactClear{};
    sim.apply(afterReactClear, 250);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, afterReactClear.lonG);
    TEST_ASSERT_FALSE(afterReactClear.musicActive);
    TEST_ASSERT_TRUE(afterReactClear.gpsFix);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 115.0f, afterReactClear.speedKmh);

    sim.triggerCorner(-0.75f, 300, 1000);
    SensorSnapshot cornerSnap{};
    sim.apply(cornerSnap, 400);
    TEST_ASSERT_TRUE(cornerSnap.simActive);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.75f, cornerSnap.latG);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, cornerSnap.lonG);

    sim.clear();
    SensorSnapshot clearedSnap{};
    sim.apply(clearedSnap, 450);
    TEST_ASSERT_FALSE(clearedSnap.simActive);
    TEST_ASSERT_FALSE(clearedSnap.musicActive);
    TEST_ASSERT_FALSE(clearedSnap.gpsFix);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, clearedSnap.lonG);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, clearedSnap.latG);
}

void test_chime_detector_detects_repeating_tone_and_rejects_noise() {
    ChimeDetector detector;
    uint16_t tone1000[128];
    uint16_t tone1500[64];
    uint16_t noise[64];

    for (size_t i = 0; i < 128; ++i) {
        const float s = std::sin(6.2831853f * 1000.0f * static_cast<float>(i) / 16000.0f);
        tone1000[i] = static_cast<uint16_t>(2048.0f + 700.0f * s);
    }
    for (size_t i = 0; i < 64; ++i) {
        const float s = std::sin(6.2831853f * 1500.0f * static_cast<float>(i) / 8000.0f);
        tone1500[i] = static_cast<uint16_t>(2048.0f + 700.0f * s);
        // Broadband pseudo-noise
        const uint32_t x = static_cast<uint32_t>(i * 1103515245u + 12345u);
        noise[i] = static_cast<uint16_t>(1800u + (x % 500u));
    }

    // Broadband noise must not trigger chime
    for (uint32_t t = 100; t <= 1200; t += 200) {
        ChimeResult r = detector.processBlock(noise, 64, 8000.0f, 0, 1.0f, t);
        TEST_ASSERT_FALSE(r.chimeActive);
    }

    // Single isolated ding does not trigger until repeated
    ChimeResult first = detector.processBlock(tone1000, 128, 16000.0f, 0, 1.0f, 2000u);
    TEST_ASSERT_FALSE(first.chimeActive);

    // Second ding 500 ms later triggers chimeActive
    ChimeResult second = detector.processBlock(tone1000, 128, 16000.0f, 0, 1.0f, 2500u);
    TEST_ASSERT_TRUE(second.chimeActive);
    TEST_ASSERT_EQUAL_UINT16(1000u, second.detectedFreqHz);

    // Learn mode locks onto 1500 Hz tone at 8000 Hz sample rate
    ChimeDetector learner;
    learner.startLearn(100u);
    bool learned = false;
    uint16_t learnedHz = 0;
    for (uint32_t t = 200; t <= 1200; t += 100) {
        ChimeResult r = learner.processBlock(tone1500, 64, 8000.0f, 0, 1.0f, t);
        if (r.learnCompleted) {
            learned = true;
            learnedHz = r.learnedFreqHz;
            break;
        }
    }
    TEST_ASSERT_TRUE(learned);
    TEST_ASSERT_EQUAL_UINT16(1500u, learnedHz);
}

void test_imu_upright_y_and_vertical_x_mounts() {
    // Upright-Y dash mount: gravity along +Y -> +Z is forward, +X is lateral
    ImuFilter uprightY;
    uprightY.calibrate(0.0f, 1.0f, 0.0f);
    const ImuReading restY = uprightY.update(0.0f, 1.0f, 0.0f, false, false, 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, restY.lonG);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, restY.latG);
    const ImuReading fwdY = uprightY.update(0.0f, 1.0f, 0.5f, false, false, 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.5f, fwdY.lonG);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, fwdY.latG);

    // Vertical-X mount: gravity along +X -> +Y is lateral
    ImuFilter vertX;
    vertX.calibrate(1.0f, 0.0f, 0.0f);
    const ImuReading latX = vertX.update(1.0f, 0.4f, 0.0f, false, false, 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.4f, latX.latG);
}

void test_beat_detector_two_beat_music_confirm_and_sensitivity() {
    BeatDetector detector;
    uint16_t samples[64]{};

    // Single isolated clap sets beat=true, musicActive=false (does not block Surprised)
    fillSquareWave(samples, 64, 2048, 500);
    const BeatResult clap1 = detector.processBlock(samples, 64, 1.0f, 1000u);
    TEST_ASSERT_TRUE(clap1.beat);
    TEST_ASSERT_FALSE(clap1.musicActive);

    // Second beat within 1500 ms confirms rhythmic music
    const BeatResult clap2 = detector.processBlock(samples, 64, 1.0f, 1400u);
    TEST_ASSERT_TRUE(clap2.beat);
    TEST_ASSERT_TRUE(clap2.musicActive);

    // Rollover across uint32_t max clears stale music hold
    fillSquareWave(samples, 64, 2048, 12);
    const BeatResult rollover = detector.processBlock(samples, 64, 1.0f, 0xFFFFFFFFu);
    TEST_ASSERT_FALSE(rollover.musicActive);
}

void test_chime_detector_target_bounds_drift_hold_and_learn_edges() {
    ChimeDetector detector;
    uint16_t tone1000[128];
    uint16_t tone2000[128];
    for (size_t i = 0; i < 128; ++i) {
        const float s1 = std::sin(6.2831853f * 1000.0f * static_cast<float>(i) / 16000.0f);
        const float s2 = std::sin(6.2831853f * 2000.0f * static_cast<float>(i) / 16000.0f);
        tone1000[i] = static_cast<uint16_t>(2048.0f + 700.0f * s1);
        tone2000[i] = static_cast<uint16_t>(2048.0f + 700.0f * s2);
    }

    // Frequency drift > 250 Hz between consecutive tones must NOT trigger
    TEST_ASSERT_FALSE(detector.processBlock(tone1000, 128, 16000.0f, 0, 1.0f, 1000u).chimeActive);
    TEST_ASSERT_FALSE(detector.processBlock(tone2000, 128, 16000.0f, 0, 1.0f, 1500u).chimeActive);

    // Locked targetFreqHz=1000 ignores 2000 Hz and triggers on repeating 1000 Hz; expires after 3000 ms
    ChimeDetector locked;
    TEST_ASSERT_FALSE(locked.processBlock(tone2000, 128, 16000.0f, 1000u, 1.0f, 1000u).chimeActive);
    TEST_ASSERT_FALSE(locked.processBlock(tone1000, 128, 16000.0f, 1000u, 1.0f, 1200u).chimeActive);
    TEST_ASSERT_TRUE(locked.processBlock(tone1000, 128, 16000.0f, 1000u, 1.0f, 1600u).chimeActive);
    TEST_ASSERT_FALSE(locked.processBlock(nullptr, 0, 0.0f, 1000u, 1.0f, 4700u).chimeActive);

    // Learn cancel & stale nowMs < learnStartMs safety + 4s timeout without tone
    ChimeDetector learner;
    learner.startLearn(1000u);
    TEST_ASSERT_TRUE(learner.isLearning());
    learner.cancelLearn();
    TEST_ASSERT_FALSE(learner.isLearning());

    learner.startLearn(2000u);
    // Stale timestamp (1990 < 2000) must NOT underflow and abort learn
    ChimeResult stale = learner.processBlock(nullptr, 0, 0.0f, 0, 1.0f, 1990u);
    TEST_ASSERT_TRUE(stale.learning);
    ChimeResult timedOut = learner.processBlock(nullptr, 0, 0.0f, 0, 1.0f, 6100u);
    TEST_ASSERT_FALSE(timedOut.learning);
    TEST_ASSERT_FALSE(timedOut.learnCompleted);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_imu_tilted_calibration_zeroes_rest_and_detects_braking);
    RUN_TEST(test_imu_axis_flip_inverts_sign);
    RUN_TEST(test_beat_detector_ignores_floating_noise_and_detects_beats);
    RUN_TEST(test_simulator_override_expires_and_handles_rollover);
    RUN_TEST(test_simulator_override_modes_and_clear);
    RUN_TEST(test_chime_detector_detects_repeating_tone_and_rejects_noise);
    RUN_TEST(test_imu_upright_y_and_vertical_x_mounts);
    RUN_TEST(test_beat_detector_two_beat_music_confirm_and_sensitivity);
    RUN_TEST(test_chime_detector_target_bounds_drift_hold_and_learn_edges);
    return UNITY_END();
}
