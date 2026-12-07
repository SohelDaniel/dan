// What rm/bidi.cpp asks of ICU, for Windows: the Mac includes its system's <unicode/uchar.h>; Windows carries
// the same library as icu.dll (Windows 10 version 1903 and later), without a header an MSYS2 build can lean on.
// The names and numbers below are ICU's own, which it never changes (uchar.h, "stable" since ICU 2.0 to 52).
// icu_win.cpp finds the five functions in icu.dll when the first is asked.
#pragma once
#include <cstdint>

typedef int32_t UChar32;
typedef enum UCharDirection {
  U_LEFT_TO_RIGHT = 0, U_RIGHT_TO_LEFT = 1, U_EUROPEAN_NUMBER = 2, U_EUROPEAN_NUMBER_SEPARATOR = 3,
  U_EUROPEAN_NUMBER_TERMINATOR = 4, U_ARABIC_NUMBER = 5, U_COMMON_NUMBER_SEPARATOR = 6, U_BLOCK_SEPARATOR = 7,
  U_SEGMENT_SEPARATOR = 8, U_WHITE_SPACE_NEUTRAL = 9, U_OTHER_NEUTRAL = 10, U_LEFT_TO_RIGHT_EMBEDDING = 11,
  U_LEFT_TO_RIGHT_OVERRIDE = 12, U_RIGHT_TO_LEFT_ARABIC = 13, U_RIGHT_TO_LEFT_EMBEDDING = 14,
  U_RIGHT_TO_LEFT_OVERRIDE = 15, U_POP_DIRECTIONAL_FORMAT = 16, U_DIR_NON_SPACING_MARK = 17, U_BOUNDARY_NEUTRAL = 18,
  U_FIRST_STRONG_ISOLATE = 19, U_LEFT_TO_RIGHT_ISOLATE = 20, U_RIGHT_TO_LEFT_ISOLATE = 21, U_POP_DIRECTIONAL_ISOLATE = 22
} UCharDirection;
typedef enum UProperty { UCHAR_BIDI_PAIRED_BRACKET_TYPE = 0x1015 } UProperty;
typedef enum UBidiPairedBracketType { U_BPT_NONE = 0, U_BPT_OPEN = 1, U_BPT_CLOSE = 2 } UBidiPairedBracketType;
enum { U_NON_SPACING_MARK = 6, U_ENCLOSING_MARK = 7, U_FORMAT_CHAR = 16 }; // of UCharCategory, the three asked about

// With no icu.dll (a Windows older than 1903) every character is an ordinary left-to-right letter: Latin is
// written as ever, Hebrew is not put in its order.
UCharDirection u_charDirection(UChar32 c);
int32_t u_getIntPropertyValue(UChar32 c, UProperty which);
UChar32 u_getBidiPairedBracket(UChar32 c);
UChar32 u_charMirror(UChar32 c);
int8_t u_charType(UChar32 c);
