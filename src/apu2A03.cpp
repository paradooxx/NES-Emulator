#include <system/apu2A03.h>
#include <system/bus.h>
#include <cmath>

// Standard NES APU lookup tables
static const uint8_t length_table[32] = {
    10, 254, 20,  2, 40,  4, 80,  6, 160,  8, 60, 10, 14, 12, 26, 14,
    12,  16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30
};

static const uint8_t duty_table[4][8] = {
    { 0, 1, 0, 0, 0, 0, 0, 0 }, // 12.5%
    { 0, 1, 1, 0, 0, 0, 0, 0 }, // 25.0%
    { 0, 1, 1, 1, 1, 0, 0, 0 }, // 50.0%
    { 1, 0, 0, 1, 1, 1, 1, 1 }  // 75.0% (inverted 25%)
};

static const uint8_t triangle_table[32] = {
    15, 14, 13, 12, 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1,  0,
     0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15
};

static const uint16_t noise_period_table[16] = {
    4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068
};

static const uint16_t dmc_rate_table[16] = {
    428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54
};

// --- Pulse Channel Implementation ---

void apu2A03::PulseChannel::reset()
{
    enabled = false;
    duty = 0;
    halt_length = false;
    constant_volume = false;
    volume_divider = 0;
    sweep_enabled = false;
    sweep_period = 0;
    sweep_negate = false;
    sweep_shift = 0;
    sweep_reload = false;
    sweep_divider = 0;
    timer = 0;
    timer_counter = 0;
    sequence_step = 0;
    length_counter = 0;
    envelope_start = false;
    envelope_divider = 0;
    decay_counter = 0;
}

void apu2A03::PulseChannel::clock_quarter()
{
    if (envelope_start)
    {
        envelope_start = false;
        decay_counter = 15;
        envelope_divider = volume_divider;
    }
    else
    {
        if (envelope_divider == 0)
        {
            envelope_divider = volume_divider;
            if (decay_counter > 0)
            {
                decay_counter--;
            }
            else if (halt_length)
            {
                decay_counter = 15;
            }
        }
        else
        {
            envelope_divider--;
        }
    }
}

void apu2A03::PulseChannel::clock_half()
{
    if (!halt_length && length_counter > 0)
    {
        length_counter--;
    }

    // Sweep unit target calculation
    uint16_t change = timer >> sweep_shift;
    int target = timer;
    if (sweep_negate)
    {
        // Pulse 1 uses ones' complement, Pulse 2 uses two's complement
        target -= isPulse1 ? (change + 1) : change;
        if (target < 0) target = 0;
    }
    else
    {
        target += change;
    }

    bool muted = (timer < 8 || target > 0x07FF);

    if (sweep_divider == 0 && sweep_enabled && sweep_shift > 0 && !muted)
    {
        timer = (uint16_t)target;
    }

    if (sweep_divider == 0 || sweep_reload)
    {
        sweep_divider = sweep_period;
        sweep_reload = false;
    }
    else
    {
        sweep_divider--;
    }
}

void apu2A03::PulseChannel::clock_timer()
{
    if (timer_counter <= 0)
    {
        timer_counter = ((int)timer + 1) * 2;
        sequence_step = (sequence_step + 1) & 7;
    }
    else
    {
        timer_counter--;
    }
}

uint8_t apu2A03::PulseChannel::get_output()
{
    if (!enabled || length_counter == 0 || timer < 8)
        return 0;

    // Check sweep muting
    uint16_t change = timer >> sweep_shift;
    int target = timer;
    if (sweep_negate)
    {
        target -= isPulse1 ? (change + 1) : change;
        if (target < 0) target = 0;
    }
    else
    {
        target += change;
    }

    if (target > 0x07FF)
        return 0;

    if (duty_table[duty][sequence_step] == 0)
        return 0;

    return constant_volume ? volume_divider : decay_counter;
}

// --- Triangle Channel Implementation ---

void apu2A03::TriangleChannel::reset()
{
    enabled = false;
    control_flag = false;
    linear_reload_value = 0;
    linear_counter = 0;
    linear_reload = false;
    timer = 0;
    timer_counter = 0;
    length_counter = 0;
    sequence_step = 0;
}

void apu2A03::TriangleChannel::clock_quarter()
{
    if (linear_reload)
    {
        linear_counter = linear_reload_value;
    }
    else if (linear_counter > 0)
    {
        linear_counter--;
    }

    if (!control_flag)
    {
        linear_reload = false;
    }
}

void apu2A03::TriangleChannel::clock_half()
{
    if (!control_flag && length_counter > 0)
    {
        length_counter--;
    }
}

void apu2A03::TriangleChannel::clock_timer()
{
    if (timer_counter <= 0)
    {
        timer_counter = timer + 1;
        if (length_counter > 0 && linear_counter > 0 && timer >= 2)
        {
            sequence_step = (sequence_step + 1) & 31;
        }
    }
    else
    {
        timer_counter--;
    }
}

uint8_t apu2A03::TriangleChannel::get_output()
{
    if (!enabled || length_counter == 0 || linear_counter == 0 || timer < 2)
        return 0;

    return triangle_table[sequence_step];
}

// --- Noise Channel Implementation ---

void apu2A03::NoiseChannel::reset()
{
    enabled = false;
    halt_length = false;
    constant_volume = false;
    volume_divider = 0;
    mode = false;
    period = 4;
    timer_counter = 0;
    lfsr = 1;
    length_counter = 0;
    envelope_start = false;
    envelope_divider = 0;
    decay_counter = 0;
}

void apu2A03::NoiseChannel::clock_quarter()
{
    if (envelope_start)
    {
        envelope_start = false;
        decay_counter = 15;
        envelope_divider = volume_divider;
    }
    else
    {
        if (envelope_divider == 0)
        {
            envelope_divider = volume_divider;
            if (decay_counter > 0)
            {
                decay_counter--;
            }
            else if (halt_length)
            {
                decay_counter = 15;
            }
        }
        else
        {
            envelope_divider--;
        }
    }
}

void apu2A03::NoiseChannel::clock_half()
{
    if (!halt_length && length_counter > 0)
    {
        length_counter--;
    }
}

void apu2A03::NoiseChannel::clock_timer()
{
    if (timer_counter <= 0)
    {
        timer_counter = period;
        uint8_t bit = mode ? 6 : 1;
        uint16_t feedback = (lfsr & 1) ^ ((lfsr >> bit) & 1);
        lfsr = (lfsr >> 1) | (feedback << 14);
    }
    else
    {
        timer_counter--;
    }
}

uint8_t apu2A03::NoiseChannel::get_output()
{
    if (!enabled || length_counter == 0 || (lfsr & 1))
        return 0;

    return constant_volume ? volume_divider : decay_counter;
}

// --- DMC Channel Implementation ---

void apu2A03::DMCChannel::reset()
{
    enabled = false;
    irq_enable = false;
    loop_flag = false;
    rate = 428;
    timer_counter = 0;
    output_level = 0;
    sample_address = 0xC000;
    sample_length = 1;
    current_address = 0xC000;
    bytes_remaining = 0;
    sample_buffer = 0;
    has_sample_buffer = false;
    shift_register = 0;
    bits_remaining = 8;
    silence = true;
}

void apu2A03::DMCChannel::clock_timer(Bus* bus, bool& irq_flag)
{
    // DMA sample fetch if buffer empty and bytes left
    if (bytes_remaining > 0 && !has_sample_buffer && bus)
    {
        sample_buffer = bus->read(current_address, true);
        has_sample_buffer = true;
        current_address++;
        if (current_address == 0)
        {
            current_address = 0x8000;
        }
        bytes_remaining--;
        if (bytes_remaining == 0)
        {
            if (loop_flag)
            {
                current_address = sample_address;
                bytes_remaining = sample_length;
            }
            else if (irq_enable)
            {
                irq_flag = true;
            }
        }
    }

    if (timer_counter <= 0)
    {
        timer_counter = rate;
        if (!silence)
        {
            if (shift_register & 1)
            {
                if (output_level <= 125) output_level += 2;
            }
            else
            {
                if (output_level >= 2) output_level -= 2;
            }
        }

        shift_register >>= 1;
        bits_remaining--;
        if (bits_remaining == 0)
        {
            bits_remaining = 8;
            if (has_sample_buffer)
            {
                shift_register = sample_buffer;
                has_sample_buffer = false;
                silence = false;
            }
            else
            {
                silence = true;
            }
        }
    }
    else
    {
        timer_counter--;
    }
}

uint8_t apu2A03::DMCChannel::get_output()
{
    return output_level;
}

// --- APU Main Class Implementation ---

apu2A03::apu2A03()
{
    pulse1.isPulse1 = true;
    pulse2.isPulse1 = false;
    reset();
}

apu2A03::~apu2A03()
{
}

void apu2A03::reset()
{
    pulse1.reset();
    pulse2.reset();
    triangle.reset();
    noise.reset();
    dmc.reset();

    mode_5step = false;
    irq_inhibit = false;
    frame_irq = false;
    dmc_irq = false;
    frame_counter_cycle = 0;

    sample_timer = 0.0;
    sample_accumulator = 0.0f;
    sample_count = 0;
    prev_sample = 0.0f;
    hp_out = 0.0f;
    lp_out = 0.0f;

    sample_buffer.clear();
}

void apu2A03::cpuWrite(uint16_t address, uint8_t data)
{
    switch (address)
    {
    // Pulse 1
    case 0x4000:
        pulse1.duty = (data >> 6) & 0x03;
        pulse1.halt_length = (data & 0x20) != 0;
        pulse1.constant_volume = (data & 0x10) != 0;
        pulse1.volume_divider = data & 0x0F;
        break;
    case 0x4001:
        pulse1.sweep_enabled = (data & 0x80) != 0;
        pulse1.sweep_period = (data >> 4) & 0x07;
        pulse1.sweep_negate = (data & 0x08) != 0;
        pulse1.sweep_shift = data & 0x07;
        pulse1.sweep_reload = true;
        break;
    case 0x4002:
        pulse1.timer = (pulse1.timer & 0x0700) | data;
        break;
    case 0x4003:
        pulse1.timer = (pulse1.timer & 0x00FF) | ((uint16_t)(data & 0x07) << 8);
        if (pulse1.enabled)
        {
            pulse1.length_counter = length_table[data >> 3];
        }
        pulse1.sequence_step = 0;
        pulse1.envelope_start = true;
        break;

    // Pulse 2
    case 0x4004:
        pulse2.duty = (data >> 6) & 0x03;
        pulse2.halt_length = (data & 0x20) != 0;
        pulse2.constant_volume = (data & 0x10) != 0;
        pulse2.volume_divider = data & 0x0F;
        break;
    case 0x4005:
        pulse2.sweep_enabled = (data & 0x80) != 0;
        pulse2.sweep_period = (data >> 4) & 0x07;
        pulse2.sweep_negate = (data & 0x08) != 0;
        pulse2.sweep_shift = data & 0x07;
        pulse2.sweep_reload = true;
        break;
    case 0x4006:
        pulse2.timer = (pulse2.timer & 0x0700) | data;
        break;
    case 0x4007:
        pulse2.timer = (pulse2.timer & 0x00FF) | ((uint16_t)(data & 0x07) << 8);
        if (pulse2.enabled)
        {
            pulse2.length_counter = length_table[data >> 3];
        }
        pulse2.sequence_step = 0;
        pulse2.envelope_start = true;
        break;

    // Triangle
    case 0x4008:
        triangle.control_flag = (data & 0x80) != 0;
        triangle.linear_reload_value = data & 0x7F;
        break;
    case 0x400A:
        triangle.timer = (triangle.timer & 0x0700) | data;
        break;
    case 0x400B:
        triangle.timer = (triangle.timer & 0x00FF) | ((uint16_t)(data & 0x07) << 8);
        if (triangle.enabled)
        {
            triangle.length_counter = length_table[data >> 3];
        }
        triangle.linear_reload = true;
        break;

    // Noise
    case 0x400C:
        noise.halt_length = (data & 0x20) != 0;
        noise.constant_volume = (data & 0x10) != 0;
        noise.volume_divider = data & 0x0F;
        break;
    case 0x400E:
        noise.mode = (data & 0x80) != 0;
        noise.period = noise_period_table[data & 0x0F];
        break;
    case 0x400F:
        if (noise.enabled)
        {
            noise.length_counter = length_table[data >> 3];
        }
        noise.envelope_start = true;
        break;

    // DMC
    case 0x4010:
        dmc.irq_enable = (data & 0x80) != 0;
        dmc.loop_flag = (data & 0x40) != 0;
        dmc.rate = dmc_rate_table[data & 0x0F];
        if (!dmc.irq_enable)
        {
            dmc_irq = false;
        }
        break;
    case 0x4011:
        dmc.output_level = data & 0x7F;
        break;
    case 0x4012:
        dmc.sample_address = 0xC000 | ((uint16_t)data << 6);
        break;
    case 0x4013:
        dmc.sample_length = ((uint16_t)data << 4) + 1;
        break;

    // Control / Status
    case 0x4015:
        pulse1.enabled = (data & 0x01) != 0;
        if (!pulse1.enabled) pulse1.length_counter = 0;

        pulse2.enabled = (data & 0x02) != 0;
        if (!pulse2.enabled) pulse2.length_counter = 0;

        triangle.enabled = (data & 0x04) != 0;
        if (!triangle.enabled) triangle.length_counter = 0;

        noise.enabled = (data & 0x08) != 0;
        if (!noise.enabled) noise.length_counter = 0;

        dmc.enabled = (data & 0x10) != 0;
        if (!dmc.enabled)
        {
            dmc.bytes_remaining = 0;
        }
        else if (dmc.bytes_remaining == 0)
        {
            dmc.current_address = dmc.sample_address;
            dmc.bytes_remaining = dmc.sample_length;
        }
        dmc_irq = false;
        break;

    // Frame Counter
    case 0x4017:
        mode_5step = (data & 0x80) != 0;
        irq_inhibit = (data & 0x40) != 0;
        if (irq_inhibit)
        {
            frame_irq = false;
        }
        frame_counter_cycle = 0;
        if (mode_5step)
        {
            clock_quarter_frame();
            clock_half_frame();
        }
        break;
    }
}

uint8_t apu2A03::cpuRead(uint16_t address, bool readOnly)
{
    if (address == 0x4015)
    {
        uint8_t status = 0;
        if (pulse1.length_counter > 0) status |= 0x01;
        if (pulse2.length_counter > 0) status |= 0x02;
        if (triangle.length_counter > 0) status |= 0x04;
        if (noise.length_counter > 0) status |= 0x08;
        if (dmc.bytes_remaining > 0) status |= 0x10;
        if (frame_irq) status |= 0x40;
        if (dmc_irq) status |= 0x80;

        if (!readOnly)
        {
            frame_irq = false;
        }
        return status;
    }
    return 0;
}

void apu2A03::clock_quarter_frame()
{
    pulse1.clock_quarter();
    pulse2.clock_quarter();
    triangle.clock_quarter();
    noise.clock_quarter();
}

void apu2A03::clock_half_frame()
{
    pulse1.clock_half();
    pulse2.clock_half();
    triangle.clock_half();
    noise.clock_half();
}

void apu2A03::clock()
{
    // Advance timers for each channel
    pulse1.clock_timer();
    pulse2.clock_timer();
    triangle.clock_timer();
    noise.clock_timer();
    dmc.clock_timer(bus, dmc_irq);

    // Frame counter sequence
    frame_counter_cycle++;
    if (!mode_5step)
    {
        if (frame_counter_cycle == 7457)
        {
            clock_quarter_frame();
        }
        else if (frame_counter_cycle == 14913)
        {
            clock_quarter_frame();
            clock_half_frame();
        }
        else if (frame_counter_cycle == 22371)
        {
            clock_quarter_frame();
        }
        else if (frame_counter_cycle == 29829)
        {
            clock_quarter_frame();
            clock_half_frame();
            if (!irq_inhibit)
            {
                frame_irq = true;
            }
        }
        else if (frame_counter_cycle >= 29830)
        {
            frame_counter_cycle = 0;
        }
    }
    else
    {
        if (frame_counter_cycle == 7457)
        {
            clock_quarter_frame();
        }
        else if (frame_counter_cycle == 14913)
        {
            clock_quarter_frame();
            clock_half_frame();
        }
        else if (frame_counter_cycle == 22371)
        {
            clock_quarter_frame();
        }
        else if (frame_counter_cycle == 37281)
        {
            clock_quarter_frame();
            clock_half_frame();
        }
        else if (frame_counter_cycle >= 37282)
        {
            frame_counter_cycle = 0;
        }
    }

    // Accumulate and downsample to 44.1 kHz
    // CPU runs at ~1.789773 MHz; sample rate is 44100 Hz (~40.58 cycles/sample)
    sample_accumulator += getOutputSample();
    sample_count++;
    sample_timer += 44100.0;
    if (sample_timer >= 1789772.727)
    {
        sample_timer -= 1789772.727;

        float raw = sample_accumulator / (float)sample_count;
        sample_accumulator = 0.0f;
        sample_count = 0;

        // 1-pole high-pass filter (90 Hz) to eliminate DC offset
        hp_out = raw - prev_sample + 0.995f * hp_out;
        prev_sample = raw;

        // 1-pole low-pass filter (14 kHz) to soften high frequencies
        lp_out = lp_out + 0.85f * (hp_out - lp_out);

        sample_buffer.push_back(lp_out);
    }
}

float apu2A03::getOutputSample()
{
    uint8_t p1 = pulse1.get_output();
    uint8_t p2 = pulse2.get_output();
    uint8_t tri = triangle.get_output();
    uint8_t n = noise.get_output();
    uint8_t d = dmc.get_output();

    float pulse_out = 0.0f;
    if (p1 + p2 > 0)
    {
        pulse_out = 95.88f / ((8128.0f / (float)(p1 + p2)) + 100.0f);
    }

    float tnd_out = 0.0f;
    if (3 * tri + 2 * n + d > 0)
    {
        tnd_out = 159.79f / ((1.0f / ((float)tri / 8227.0f + (float)n / 12241.0f + (float)d / 22638.0f)) + 100.0f);
    }

    return pulse_out + tnd_out;
}

std::vector<float> apu2A03::drainSamples()
{
    std::vector<float> out;
    out.swap(sample_buffer);
    return out;
}
