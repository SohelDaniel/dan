// rm/icu_win.hpp: the five ICU functions, looked up in Windows' own icu.dll.
#include "icu_win.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace {
struct Icu {
  UCharDirection (*direction)(UChar32) = nullptr;
  int32_t (*property)(UChar32, UProperty) = nullptr;
  UChar32 (*bracket)(UChar32) = nullptr;
  UChar32 (*mirror)(UChar32) = nullptr;
  int8_t (*type)(UChar32) = nullptr;
  Icu() {
    HMODULE dll = LoadLibraryExW(L"icu.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) return;
    auto find = [dll](const char *name) { return (void *)GetProcAddress(dll, name); };
    direction = (decltype(direction))find("u_charDirection");
    property = (decltype(property))find("u_getIntPropertyValue");
    bracket = (decltype(bracket))find("u_getBidiPairedBracket");
    mirror = (decltype(mirror))find("u_charMirror");
    type = (decltype(type))find("u_charType");
  }
};
const Icu &icu() { static const Icu it; return it; }
} // namespace

UCharDirection u_charDirection(UChar32 c) { return icu().direction ? icu().direction(c) : U_LEFT_TO_RIGHT; }
int32_t u_getIntPropertyValue(UChar32 c, UProperty which) { return icu().property ? icu().property(c, which) : 0; }
UChar32 u_getBidiPairedBracket(UChar32 c) { return icu().bracket ? icu().bracket(c) : c; }
UChar32 u_charMirror(UChar32 c) { return icu().mirror ? icu().mirror(c) : c; }
int8_t u_charType(UChar32 c) { return icu().type ? icu().type(c) : 0; }
