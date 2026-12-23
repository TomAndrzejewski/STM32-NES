/*
 * CppRuntime.cpp
 *
 * C++ runtime hooks that the compiler may reference even though the project
 * never uses them. Each one ends in an assert instead of a silent hang.
 */

#include <cstddef>

#include "BoardAssert.h"


//----------------
// PUBLIC FUNCTIONS
//----------------

// Referenced by the deleting destructor of every class with a virtual destructor.
// There is no heap, so nothing is ever deleted: reaching it means a delete expression in the code.
void operator delete(void* ptr) noexcept
{
	(void)ptr;
	BOARD_ASSERT(false);
}

void operator delete(void* ptr, std::size_t size) noexcept
{
	(void)ptr;
	(void)size;
	BOARD_ASSERT(false);
}

// Called when a pure virtual function is invoked, e.g. from a constructor or destructor
// of an abstract base class: check virtual calls made during construction or destruction.
extern "C" void __cxa_pure_virtual(void)
{
	BOARD_ASSERT(false);
}
