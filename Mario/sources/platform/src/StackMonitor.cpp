/*
 * StackMonitor.cpp
 *
 *  Created on: 24 gru 2026
 *      Author: tomasz
 */

#include "StackMonitor.h"

#include <cstdint>

#include "stm32f446xx.h" // IWYU pragma: keep
#include "core_cm4.h"

#include "CppStrict.h"


//----------------
// PRIVATE TYPES AND VARIABLES
//----------------
// Start of free RAM after .bss and the top of RAM, both from the linker script
extern "C" std::uint32_t _end[];
extern "C" std::uint32_t _estack[];

namespace {

constexpr std::uint32_t kPattern = 0xA5A5A5A5u;

// Words just below the current stack pointer left unpainted while painting
constexpr std::uint32_t kSafetyWords = 16;

} // namespace


//----------------
// PUBLIC FUNCTIONS
//----------------
void StackMonitor::Init()
{
	std::uint32_t* const limit = reinterpret_cast<std::uint32_t*>(__get_MSP()) - kSafetyWords;

	for (std::uint32_t* word = _end; word < limit; word++) {
		*word = kPattern;
	}
}

std::uint32_t StackMonitor::MaxUsage()
{
	// The lowest word that no longer holds the pattern marks the deepest stack use
	const std::uint32_t* const top = _estack;
	const std::uint32_t* word = _end;

	while (word < top && *word == kPattern) {
		word++;
	}

	return static_cast<std::uint32_t>(top - word) * sizeof(std::uint32_t);
}
