#pragma once

#include <cstdint>

constexpr int RDP_VECTOR_SIZE = 8;
constexpr std::uint16_t RDP_MODEL_VERSION = 1;
constexpr std::uint8_t RDP_QUANTIZATION_BITS = 8;

enum RdpInjectionMode : std::uint8_t {
    RDP_INJECT_NONE = 0,
    RDP_INJECT_TRANSIENT_STATE = 1,
    RDP_INJECT_PERSISTENT_STATE = 2
};

enum RdpStatus : std::uint8_t {
    RDP_STATUS_OK = 0,
    RDP_STATUS_RECOVERED = 1,
    RDP_STATUS_MODEL_INTEGRITY_FAULT = 2,
    RDP_STATUS_INPUT_INTEGRITY_FAULT = 3,
    RDP_STATUS_COMPATIBILITY_FAULT = 4,
    RDP_STATUS_SAFE_STATE = 5
};

enum RdpRecoveryAction : std::uint8_t {
    RDP_ACTION_NONE = 0,
    RDP_ACTION_PIPELINE_RESTART = 1,
    RDP_ACTION_MODEL_FALLBACK = 2,
    RDP_ACTION_INPUT_REJECT = 3,
    RDP_ACTION_COMPATIBILITY_REJECT = 4,
    RDP_ACTION_SAFE_STATE = 5
};

std::uint16_t resilience_crc16(const std::int8_t values[RDP_VECTOR_SIZE]);

extern "C" void resilient_dot_product(
    const std::int8_t samples[RDP_VECTOR_SIZE],
    const std::int8_t weights[RDP_VECTOR_SIZE],
    std::uint16_t expected_input_crc,
    std::uint16_t expected_model_crc,
    std::uint16_t model_version,
    std::uint8_t quantization_bits,
    std::uint8_t injection_mode,
    std::uint8_t clear_diagnostics,
    std::int32_t *result,
    std::uint8_t *status,
    std::uint8_t *attempts,
    std::uint8_t *last_action,
    std::uint32_t *transaction_count,
    std::uint32_t *detection_count,
    std::uint32_t *recovery_count,
    std::uint32_t *safe_state_count);
