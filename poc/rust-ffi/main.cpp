#include "amfp_core_poc.h"
#include <cstdio>
#include <cstring>
int main() {
    const char* s = "\xE8\xB1\xAC\xE6\xA9\x9F\xE5\x99\xA8 ok"; // 豬機器 ok (UTF-8)
    char* r = amfp_describe_utf8(reinterpret_cast<const uint8_t*>(s), std::strlen(s));
    std::printf("abi=%u sizeof(void*)=%u -> %s\n", amfp_abi_version(), (unsigned)sizeof(void*), r ? r : "(null)");
    amfp_string_free(r);
    return r ? 0 : 1;
}
