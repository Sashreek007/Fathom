// The ways to measure how close two vectors are.
#pragma once

#include <cstdint>

namespace fathom::common {

// These numbers go over the network, so they never change.
enum class Metric : uint32_t { kL2 = 0, kInnerProduct = 1 };

}  // namespace fathom::common
