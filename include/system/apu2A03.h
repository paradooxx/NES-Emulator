#pragma once

#include <cstdint>
#include <vector>

class Bus;

class apu2A03
{
public:
    apu2A03();
    ~apu2A03();

    void connectBus(Bus* b) { bus = b; }

    void cpuWrite(uint16_t address, uint8_t data);
    uint8_t cpuRead(uint16_t address, bool readOnly = false);

    void clock();
    void reset();

    bool irq() const { return frame_irq || dmc_irq; }

    float getOutputSample();
    std::vector<float> drainSamples();

private:
    Bus* bus = nullptr;

    // Pulse Channels (1 and 2)
    struct PulseChannel
    {
        bool isPulse1 = true;
        bool enabled = false;

        uint8_t duty = 0;
        bool halt_length = false;
        bool constant_volume = false;
        uint8_t volume_divider = 0;

        bool sweep_enabled = false;
        uint8_t sweep_period = 0;
        bool sweep_negate = false;
        uint8_t sweep_shift = 0;
        bool sweep_reload = false;
        uint8_t sweep_divider = 0;

        uint16_t timer = 0;
        int16_t timer_counter = 0;
        uint8_t sequence_step = 0;
        uint8_t length_counter = 0;

        bool envelope_start = false;
        uint8_t envelope_divider = 0;
        uint8_t decay_counter = 0;

        void clock_quarter();
        void clock_half();
        void clock_timer();
        uint8_t get_output();
        void reset();
    } pulse1, pulse2;

    // Triangle Channel
    struct TriangleChannel
    {
        bool enabled = false;
        bool control_flag = false;
        uint8_t linear_reload_value = 0;
        uint8_t linear_counter = 0;
        bool linear_reload = false;

        uint16_t timer = 0;
        int16_t timer_counter = 0;
        uint8_t length_counter = 0;
        uint8_t sequence_step = 0;

        void clock_quarter();
        void clock_half();
        void clock_timer();
        uint8_t get_output();
        void reset();
    } triangle;

    // Noise Channel
    struct NoiseChannel
    {
        bool enabled = false;
        bool halt_length = false;
        bool constant_volume = false;
        uint8_t volume_divider = 0;

        bool mode = false;
        uint16_t period = 4;
        int16_t timer_counter = 0;
        uint16_t lfsr = 1;

        uint8_t length_counter = 0;
        bool envelope_start = false;
        uint8_t envelope_divider = 0;
        uint8_t decay_counter = 0;

        void clock_quarter();
        void clock_half();
        void clock_timer();
        uint8_t get_output();
        void reset();
    } noise;

    // Delta Modulation Channel (DMC)
    struct DMCChannel
    {
        bool enabled = false;
        bool irq_enable = false;
        bool loop_flag = false;
        uint16_t rate = 428;
        int16_t timer_counter = 0;

        uint8_t output_level = 0;
        uint16_t sample_address = 0xC000;
        uint16_t sample_length = 1;
        uint16_t current_address = 0xC000;
        uint16_t bytes_remaining = 0;

        uint8_t sample_buffer = 0;
        bool has_sample_buffer = false;
        uint8_t shift_register = 0;
        uint8_t bits_remaining = 8;
        bool silence = true;

        void clock_timer(Bus* bus, bool& irq_flag);
        uint8_t get_output();
        void reset();
    } dmc;

    // Frame counter
    bool mode_5step = false;
    bool irq_inhibit = false;
    bool frame_irq = false;
    bool dmc_irq = false;
    uint32_t frame_counter_cycle = 0;

    void clock_quarter_frame();
    void clock_half_frame();

    // Downsampling & audio filters for 44.1 kHz output
    double sample_timer = 0.0;
    float sample_accumulator = 0.0f;
    int sample_count = 0;
    float prev_sample = 0.0f;
    float hp_out = 0.0f;
    float lp_out = 0.0f;

    std::vector<float> sample_buffer;
};
