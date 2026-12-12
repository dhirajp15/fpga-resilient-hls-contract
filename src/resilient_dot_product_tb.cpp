#include "resilient_dot_product.hpp"

#include <cstdint>
#include <iostream>

namespace {

struct Outputs {
    std::int32_t result = 0;
    std::uint8_t status = 0;
    std::uint8_t attempts = 0;
    std::uint8_t action = 0;
    std::uint32_t transactions = 0;
    std::uint32_t detections = 0;
    std::uint32_t recoveries = 0;
    std::uint32_t safe_states = 0;
};

Outputs run_case(const std::int8_t samples[RDP_VECTOR_SIZE],
                 const std::int8_t weights[RDP_VECTOR_SIZE],
                 std::uint16_t input_crc,
                 std::uint16_t model_crc,
                 std::uint16_t version,
                 std::uint8_t quant_bits,
                 std::uint8_t injection,
                 bool clear) {
    Outputs out;
    resilient_dot_product(samples, weights, input_crc, model_crc, version,
                          quant_bits, injection, clear ? 1u : 0u, &out.result,
                          &out.status, &out.attempts, &out.action,
                          &out.transactions, &out.detections, &out.recoveries,
                          &out.safe_states);
    return out;
}

bool check(const char *name,
           const Outputs &out,
           std::int32_t expected_result,
           std::uint8_t expected_status,
           std::uint8_t expected_attempts,
           std::uint8_t expected_action) {
    const bool passed = out.result == expected_result &&
                        out.status == expected_status &&
                        out.attempts == expected_attempts &&
                        out.action == expected_action;
    std::cout << name << ": result=" << out.result
              << " status=" << static_cast<unsigned>(out.status)
              << " attempts=" << static_cast<unsigned>(out.attempts)
              << " action=" << static_cast<unsigned>(out.action)
              << " counters={tx:" << out.transactions
              << ",det:" << out.detections
              << ",rec:" << out.recoveries
              << ",safe:" << out.safe_states << "} "
              << (passed ? "PASS" : "FAIL") << '\n';
    return passed;
}

}  // namespace

int main() {
    const std::int8_t samples[RDP_VECTOR_SIZE] = {3, -2, 7, 1, -4, 5, 2, -1};
    const std::int8_t weights[RDP_VECTOR_SIZE] = {2, 4, -1, 3, 2, -3, 5, 1};
    constexpr std::int32_t expected_dot_product = -20;

    const std::uint16_t input_crc = resilience_crc16(samples);
    const std::uint16_t model_crc = resilience_crc16(weights);
    bool passed = true;

    Outputs out = run_case(samples, weights, input_crc, model_crc,
                           RDP_MODEL_VERSION, RDP_QUANTIZATION_BITS,
                           RDP_INJECT_NONE, true);
    passed &= check("nominal", out, expected_dot_product, RDP_STATUS_OK, 1,
                    RDP_ACTION_NONE);

    out = run_case(samples, weights, input_crc, model_crc, RDP_MODEL_VERSION,
                   RDP_QUANTIZATION_BITS, RDP_INJECT_TRANSIENT_STATE, false);
    passed &= check("transient-state-fault", out, expected_dot_product,
                    RDP_STATUS_RECOVERED, 2, RDP_ACTION_PIPELINE_RESTART);

    out = run_case(samples, weights, input_crc, model_crc, RDP_MODEL_VERSION,
                   RDP_QUANTIZATION_BITS, RDP_INJECT_PERSISTENT_STATE, false);
    passed &= check("persistent-state-fault", out, 0, RDP_STATUS_SAFE_STATE,
                    2, RDP_ACTION_SAFE_STATE);

    std::int8_t corrupt_weights[RDP_VECTOR_SIZE];
    for (int i = 0; i < RDP_VECTOR_SIZE; ++i) {
        corrupt_weights[i] = weights[i];
    }
    corrupt_weights[2] ^= 0x01;
    out = run_case(samples, corrupt_weights, input_crc, model_crc,
                   RDP_MODEL_VERSION, RDP_QUANTIZATION_BITS, RDP_INJECT_NONE,
                   false);
    passed &= check("model-integrity-fault", out, 0,
                    RDP_STATUS_MODEL_INTEGRITY_FAULT, 0,
                    RDP_ACTION_MODEL_FALLBACK);

    std::int8_t corrupt_samples[RDP_VECTOR_SIZE];
    for (int i = 0; i < RDP_VECTOR_SIZE; ++i) {
        corrupt_samples[i] = samples[i];
    }
    corrupt_samples[5] ^= 0x01;
    out = run_case(corrupt_samples, weights, input_crc, model_crc,
                   RDP_MODEL_VERSION, RDP_QUANTIZATION_BITS, RDP_INJECT_NONE,
                   false);
    passed &= check("input-integrity-fault", out, 0,
                    RDP_STATUS_INPUT_INTEGRITY_FAULT, 0,
                    RDP_ACTION_INPUT_REJECT);

    out = run_case(samples, weights, input_crc, model_crc,
                   RDP_MODEL_VERSION + 1, RDP_QUANTIZATION_BITS,
                   RDP_INJECT_NONE, false);
    passed &= check("compatibility-fault", out, 0,
                    RDP_STATUS_COMPATIBILITY_FAULT, 0,
                    RDP_ACTION_COMPATIBILITY_REJECT);

    const bool counters_ok = out.transactions == 6 && out.detections == 3 &&
                             out.recoveries == 1 && out.safe_states == 4;
    std::cout << "final-counter-check: " << (counters_ok ? "PASS" : "FAIL")
              << '\n';
    passed &= counters_ok;

    std::cout << (passed ? "RESILIENCE TEST PASSED" : "RESILIENCE TEST FAILED")
              << '\n';
    return passed ? 0 : 1;
}
