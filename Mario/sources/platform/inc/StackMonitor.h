/*
 * StackMonitor.h
 *
 *  Created on: 24 gru 2026
 *      Author: tomasz
 */

#pragma once

#include <cstdint>

namespace StackMonitor {

// Fills the free RAM below the stack with a known pattern, call it first in main()
void Init();

// Deepest stack usage since start, in bytes
[[nodiscard]] std::uint32_t MaxUsage();

} // namespace StackMonitor
