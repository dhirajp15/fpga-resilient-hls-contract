#include "resilient_dot_product.hpp"

std::uint16_t resilience_crc16(const std::int8_t values[RDP_VECTOR_SIZE]) {
    std::uint16_t crc = 0xFFFFu;
    for (int i = 0; i < RDP_VECTOR_SIZE; ++i) {
        crc ^= static_cast<std::uint16_t>(static_cast<std::uint8_t>(values[i])) << 8;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000u) != 0u
                      ? static_cast<std::uint16_t>((crc << 1) ^ 0x1021u)
                      : static_cast<std::uint16_t>(crc << 1);
        }
    }
    return crc;
}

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
    std::uint32_t *safe_state_count) {
    static std::uint32_t transactions = 0;
    static std::uint32_t detections = 0;
    static std::uint32_t recoveries = 0;
    static std::uint32_t safe_states = 0;

    if (clear_diagnostics != 0u) {
        transactions = 0;
        detections = 0;
        recoveries = 0;
        safe_states = 0;
    }

    ++transactions;
    *result = 0;
    *status = RDP_STATUS_OK;
    *attempts = 0;
    *last_action = RDP_ACTION_NONE;

    if (model_version != RDP_MODEL_VERSION ||
        quantization_bits != RDP_QUANTIZATION_BITS) {
        *status = RDP_STATUS_COMPATIBILITY_FAULT;
        *last_action = RDP_ACTION_COMPATIBILITY_REJECT;
        ++safe_states;
    } else if (resilience_crc16(weights) != expected_model_crc) {
        *status = RDP_STATUS_MODEL_INTEGRITY_FAULT;
        *last_action = RDP_ACTION_MODEL_FALLBACK;
        ++safe_states;
    } else if (resilience_crc16(samples) != expected_input_crc) {
        *status = RDP_STATUS_INPUT_INTEGRITY_FAULT;
        *last_action = RDP_ACTION_INPUT_REJECT;
        ++safe_states;
    } else {
        bool completed = false;
        for (int attempt = 0; attempt < 2; ++attempt) {
            *attempts = static_cast<std::uint8_t>(attempt + 1);
            std::int32_t accumulator_a = 0;
            std::int32_t accumulator_b = 0;
            bool mismatch = false;

            for (int i = 0; i < RDP_VECTOR_SIZE; ++i) {
                const std::int32_t product_a =
                    static_cast<std::int32_t>(samples[i]) *
                    static_cast<std::int32_t>(weights[i]);
                const std::int32_t product_b =
                    static_cast<std::int32_t>(samples[i]) *
                    static_cast<std::int32_t>(weights[i]);
                accumulator_a += product_a;
                accumulator_b += product_b;

                const bool inject_transient =
                    injection_mode == RDP_INJECT_TRANSIENT_STATE && attempt == 0;
                const bool inject_persistent =
                    injection_mode == RDP_INJECT_PERSISTENT_STATE;
                if (i == 3 && (inject_transient || inject_persistent)) {
                    accumulator_a ^= (1 << 9);
                }

                if (accumulator_a != accumulator_b) {
                    mismatch = true;
                    ++detections;
                    break;
                }
            }

            if (!mismatch) {
                *result = accumulator_a;
                completed = true;
                if (attempt == 0) {
                    *status = RDP_STATUS_OK;
                    *last_action = RDP_ACTION_NONE;
                } else {
                    *status = RDP_STATUS_RECOVERED;
                    *last_action = RDP_ACTION_PIPELINE_RESTART;
                    ++recoveries;
                }
                break;
            }
        }

        if (!completed) {
            *result = 0;
            *status = RDP_STATUS_SAFE_STATE;
            *last_action = RDP_ACTION_SAFE_STATE;
            ++safe_states;
        }
    }

    *transaction_count = transactions;
    *detection_count = detections;
    *recovery_count = recoveries;
    *safe_state_count = safe_states;
}
