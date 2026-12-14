#include <unity.h>

#include <cstdint>

#include "BuzzerSequencer.h"
#include "ConfigModel.h"
#include "PersonalityEngine.h"
#include "SensorSnapshot.h"
#include "SimulatorOverride.h"

void setUp() {}
void tearDown() {}

void test_buzzer_sequencer_plays_notes_and_respects_mute() {
    {
        BuzzerSequencer buzzer;
        TEST_ASSERT_FALSE(buzzer.isBusy());
        TEST_ASSERT_EQUAL_UINT16(0, buzzer.tick(0, false));

        buzzer.enqueue(SoundEvent::Boot);
        TEST_ASSERT_TRUE(buzzer.isBusy());

        bool sawNonZero = false;
        uint16_t lastFreq = 0;
        for (uint32_t t = 0; t <= 1000; t += 20) {
            const uint16_t freq = buzzer.tick(t, false);
            if (freq > 0) {
                sawNonZero = true;
            }
            lastFreq = freq;
        }
        TEST_ASSERT_TRUE(sawNonZero);
        TEST_ASSERT_EQUAL_UINT16(0, lastFreq);
        TEST_ASSERT_FALSE(buzzer.isBusy());
    }

    {
        BuzzerSequencer mutedBuzzer;
        mutedBuzzer.enqueue(SoundEvent::Boot);
        TEST_ASSERT_TRUE(mutedBuzzer.isBusy());

        for (uint32_t t = 0; t <= 1000; t += 20) {
            TEST_ASSERT_EQUAL_UINT16(0, mutedBuzzer.tick(t, true));
        }
        TEST_ASSERT_FALSE(mutedBuzzer.isBusy());
    }
}

void test_buzzer_sequencer_circular_buffer_and_rollover() {
    BuzzerSequencer buzzer;

    // None should not enqueue anything
    buzzer.enqueue(SoundEvent::None);
    TEST_ASSERT_FALSE(buzzer.isBusy());

    // Enqueue beyond 16-slot buffer capacity (10 * 2 notes = 20 notes)
    for (int i = 0; i < 10; ++i) {
        buzzer.enqueue(SoundEvent::HardBrake);
    }
    TEST_ASSERT_TRUE(buzzer.isBusy());

    uint32_t t = 0xFFFFFFE0u;
    int safetySteps = 0;
    bool sawTone = false;
    while (buzzer.isBusy() && safetySteps < 200) {
        const uint16_t f = buzzer.tick(t, false);
        if (f > 0) {
            sawTone = true;
        }
        t += 25u;
        ++safetySteps;
    }
    TEST_ASSERT_TRUE(sawTone);
    TEST_ASSERT_FALSE(buzzer.isBusy());
    TEST_ASSERT_EQUAL_UINT16(0, buzzer.tick(t, false));
}

void test_simulator_drives_personality_states() {
    SimulatorOverride sim;
    PersonalityEngine engine;
    DottieConfig cfg = makeDefaultConfig();

    sim.triggerDance(100, 3000);
    sim.triggerBrake(500, 500);

    SensorSnapshot s1{};
    sim.apply(s1, 200);
    PersonalityOutput o1 = engine.update(s1, cfg, 200);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ReactionState::Dancing), static_cast<uint8_t>(o1.state));

    SensorSnapshot s2{};
    sim.apply(s2, 550);
    PersonalityOutput o2 = engine.update(s2, cfg, 550);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ReactionState::HardBrake), static_cast<uint8_t>(o2.state));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(SoundEvent::HardBrake), static_cast<uint8_t>(o2.sound));

    // After brake sim + 900 ms hold expire (550 + 950 = 1500), returns to Dancing
    SensorSnapshot s3{};
    sim.apply(s3, 1500);
    PersonalityOutput o3 = engine.update(s3, cfg, 1500);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(ReactionState::Dancing), static_cast<uint8_t>(o3.state));
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_buzzer_sequencer_plays_notes_and_respects_mute);
    RUN_TEST(test_buzzer_sequencer_circular_buffer_and_rollover);
    RUN_TEST(test_simulator_drives_personality_states);
    return UNITY_END();
}
