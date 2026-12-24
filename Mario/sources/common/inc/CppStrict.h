#pragma once

// Extra compiler checks for code written in the project's C++ style.
// Include as the last header of a .cpp file: the checks cover the code below the include.

#ifndef __cplusplus
#error "CppStrict.h is for C++ files only"
#endif

#pragma GCC diagnostic error "-Wold-style-cast"


// IWYU pragma: always_keep