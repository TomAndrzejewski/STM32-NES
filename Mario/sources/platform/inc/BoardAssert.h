#ifndef SOURCES_INC_BOARD_ASSERT_H_
#define SOURCES_INC_BOARD_ASSERT_H_

// Checks an assumption that only a bug in the code can break.
// Active in Release builds as well.
#define BOARD_ASSERT(cond) \
	do { \
		if (!(cond)) { BOARD_AssertFailed(__func__, __LINE__); } \
	} while (0)

#ifdef __cplusplus
extern "C" {
#endif

void BOARD_AssertFailed(const char* func, int line) __attribute__((noreturn));

#ifdef __cplusplus
}
#endif

#endif /* SOURCES_INC_BOARD_ASSERT_H_ */