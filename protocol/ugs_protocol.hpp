#ifndef EX_PROTOCOL
#define EX_PROTOCOL

#include <cstdint>

namespace ugs::proto {


constexpr uint16_t kAudioIqPairsPerPacket = 256;

enum class MsgId : uint8_t {
    // 0x00 - 0x1F: System & Link Management
    Invalid         = 0x00,
    Status          = 0x01, // sent at 1 Hz. Acts as a heartbeat.
    Ack             = 0x02,


    // 0x20 - 0x3F: Commands (Laptop => stm32)
    CmdSetMode      = 0x20,
    CmdSyncTime     = 0x21,
    CmdConfigure    = 0x22,


    // 0x40 - 0x5F: Raw Sensor Streams (only valid during certian test submodes)
    StreamAudioIQ   = 0x40,
    StreamMag       = 0x41,
    StreamEnv       = 0x42,

    // 0x60 - 0x7F: Processed Events (only valid during operate)
    Detection       = 0x60 
};

enum class Mode : uint8_t {
    Initialize      = 0x01,
    Standby         = 0x02, // idle (able to configure here)
    Operate         = 0x03,
    Test            = 0x04,
    Bit             = 0x05,  // test various hardware components
    Degraded        = 0x06
};

// not a bit flag as these operate modes are mutually exclusive
enum class OperateSubMode : uint8_t {
    Normal          = 0x01, // audio threshold trigger
    Stealth         = 0x02  // sd card logging only
};

// bit flag for test submode as these modes are inclusive of one another
enum class TestSubMode : uint8_t {
    StreamAudio     = 0x01,
    StreamEnv       = 0x02,
    StreamMag       = 0x04
};

// Header and Footer that ever message is wrapped in
struct __attribute__((packed)) MsgHeader {
    uint16_t magic;       // 0x5547
    uint8_t  version;
    MsgId    msg_id;
    uint16_t seq_num;
    uint16_t payload_len;
    uint64_t timestamp_us;
};

struct __attribute__((packed)) MsgFooter {
    uint16_t crc16;
    uint16_t reserved;
};


// System and Link Management
struct __attribute__((packed)) UGSStatusPayload {
    uint64_t uptime_ms;
    uint16_t error_flags; // no error flags defined at this time
    Mode mode;
    uint8_t submode;
};

struct __attribute__((packed)) AckPayload {
    uint16_t acked_seq_num;
    uint16_t reserved;
};

struct __attribute__((packed)) InvalidPayload {
    uint16_t acked_seq_num;
    uint16_t reserved;
};

// Commands that can be sent to laptop

struct __attribute__((packed)) CmdSetModePayload {
    Mode mode;
    uint8_t submode;
    uint8_t reserved[2];
};
static_assert(sizeof(CmdSetModePayload) == 4, "CmdSetModePayload must be 4 bytes");

// This could be combined with some 1PPS signal
// Or changed to an NTP style exchange
struct __attribute__((packed)) CmdSyncTimePayload {
    uint64_t unix_time_us; // UTC microseconds since 1970-01-01 00:00:00
};

// only a placeholder for now until we need configuration
struct __attribute__((packed)) CmdConfigurePayload {
};


// Outputs for test modes

struct __attribute__((packed)) StreamAudioIqPayload{
    uint32_t sample_rate_hz;
    uint16_t num_pairs;
    uint16_t reserved;
    int16_t iq_data[kAudioIqPairsPerPacket * 2]; // Interleaved: I0, Q0, I1, Q1
};

struct __attribute__((packed)) StreamMagPayload{
    float x_ut; // Microtesla
    float y_ut;
    float z_ut;
};

struct __attribute__((packed)) StreamEnvPayload {
    float temp_c; // Degree Celsius
    float pressure_hpa; // Hectopascals (mbar)
    float humidity_rh; // Relative humidity (%)
};


// Core output during operation

struct __attribute__((packed)) DetectionPayload {
    uint32_t    event_id;       // used to help correlate UDP with SD card
    uint8_t     confidence;     // 0-100 confidence or SNR tier
    uint8_t     reserved[3];
    float       acoustic_rms;   // Acoustic energy/RMS at trigger
    float       peak_freq_hz;   // Peak FFT bin frequency (0.0f if N/A)
    float       mag_delta_ut;   // Magnetic anomaly magnitude from baseline
    float       temp_c;          // Environmental snapshot at trigger
    float       pressure_hpa;
    float       humidity_rh;
};


} // namespace ugs::proto



#endif
