/*
 * FaultHandler.h
 *
 *  Created on: 24 gru 2026
 *      Author: tomasz
 */

#pragma once

namespace FaultHandler {

// Turns on MemManage, BusFault and UsageFault, which otherwise escalate to HardFault
void Init();

} // namespace FaultHandler

// Fault exception handlers placed in the vector table by the startup code
extern "C" {
void HardFault_Handler();
void MemManage_Handler();
void BusFault_Handler();
void UsageFault_Handler();
}
