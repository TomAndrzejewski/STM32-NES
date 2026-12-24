/*
 * FaultHandler.cpp
 *
 *  Created on: 24 gru 2026
 *      Author: tomasz
 */

#include "FaultHandler.h"

#include <cstdint>

#include "stm32f446xx.h"

#include "printf_logger.h"
#include "CppStrict.h"


//----------------
// PRIVATE TYPES AND VARIABLES
//----------------
namespace {

// Registers saved by the core on the stack on exception entry
struct ExceptionFrame {
	std::uint32_t r0;
	std::uint32_t r1;
	std::uint32_t r2;
	std::uint32_t r3;
	std::uint32_t r12;
	std::uint32_t lr;
	std::uint32_t pc;
	std::uint32_t xpsr;
};

static_assert(sizeof(ExceptionFrame) == 8 * sizeof(std::uint32_t), "frame layout must match the core");

struct Info {
	std::uint32_t exceptionNumber;
	std::uint32_t pc;
	std::uint32_t lr;
	std::uint32_t xpsr;
	std::uint32_t excReturn;
	std::uint32_t cfsr;
	std::uint32_t hfsr;
	std::uint32_t mmfar;
	std::uint32_t bfar;
};

// Last fault, kept in RAM so a debugger attached later can still read it
volatile Info info_;

} // namespace


//----------------
// PRIVATE FUNCTION PROTOTYPES
//----------------
// Entered from the handler assembly by name, so it needs C linkage
extern "C" [[noreturn]] void FAULT_Report(const ExceptionFrame* frame, std::uint32_t excReturn);

namespace {

const char* Name(std::uint32_t exceptionNumber);
bool IsDebuggerAttached();

} // namespace


//----------------
// PUBLIC FUNCTIONS
//----------------
void FaultHandler::Init()
{
	SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk | SCB_SHCSR_BUSFAULTENA_Msk | SCB_SHCSR_USGFAULTENA_Msk;
}

// Passes the stack frame saved by the core and EXC_RETURN to the report function.
// Bit 2 of EXC_RETURN (in LR) tells whether the frame was pushed on MSP or PSP.
extern "C" __attribute__((naked)) void HardFault_Handler()
{
	__asm volatile(
		"tst lr, #4		\n"
		"ite eq			\n"
		"mrseq r0, msp	\n"
		"mrsne r0, psp	\n"
		"mov r1, lr		\n"
		"b FAULT_Report	\n"
	);
}

// All faults share one entry, the report reads which one is active
extern "C" void MemManage_Handler() __attribute__((alias("HardFault_Handler"), copy(HardFault_Handler)));
extern "C" void BusFault_Handler() __attribute__((alias("HardFault_Handler"), copy(HardFault_Handler)));
extern "C" void UsageFault_Handler() __attribute__((alias("HardFault_Handler"), copy(HardFault_Handler)));


//----------------
// PRIVATE FUNCTIONS
//----------------
extern "C" __attribute__((used)) void FAULT_Report(const ExceptionFrame* frame, std::uint32_t excReturn)
{
	__disable_irq(); // stop DMA/sound, the game state can no longer be trusted

	// Where the fault happened and what the fault status registers say about it
	info_.exceptionNumber = SCB->ICSR & SCB_ICSR_VECTACTIVE_Msk;
	info_.pc = frame->pc;
	info_.lr = frame->lr;
	info_.xpsr = frame->xpsr;
	info_.excReturn = excReturn;
	info_.cfsr = SCB->CFSR;
	info_.hfsr = SCB->HFSR;
	info_.mmfar = SCB->MMFAR;
	info_.bfar = SCB->BFAR;

	printf_v("\n### FAULT: %s ###\n", Name(info_.exceptionNumber));
	printf_v("PC: 0x%x LR: 0x%x xPSR: 0x%x EXC_RETURN: 0x%x\n", info_.pc, info_.lr, info_.xpsr, info_.excReturn);
	printf_v("CFSR: 0x%x HFSR: 0x%x\n", info_.cfsr, info_.hfsr);

	// Fault addresses are meaningful only when their valid bits are set
	if (info_.cfsr & SCB_CFSR_MMARVALID_Msk) {
		printf_v("MMFAR: 0x%x\n", info_.mmfar);
	}
	if (info_.cfsr & SCB_CFSR_BFARVALID_Msk) {
		printf_v("BFAR: 0x%x\n", info_.bfar);
	}

	// Without a debugger a breakpoint would escalate to another fault
	if (IsDebuggerAttached()) {
		__BKPT(0);
	}

	while (true) {
	}
}

namespace {

// Exception numbers of the faults (PM0214, Exception types)
const char* Name(std::uint32_t exceptionNumber)
{
	switch (exceptionNumber) {
	case 3:
		return "HardFault";
	case 4:
		return "MemManage";
	case 5:
		return "BusFault";
	case 6:
		return "UsageFault";
	default:
		return "unknown";
	}
}

bool IsDebuggerAttached()
{
	return (CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0;
}

} // namespace
