// Trophy Cabinet: a Swofty Launcher addon for F1 25.
// Offline achievements. Every game value comes from the Swofty std library; the addon resolves no
// bindings, registers no mixins and reads no memory itself.
#include <swofty/events.hpp>
#include <swofty/mixin.hpp>

#include <cstdarg>
#include <cstdio>

namespace {

#ifdef TC_TEST_BUILD
constexpr const char *kVersion = "v1.0.0-tc0";
#else
constexpr const char *kVersion = "v1.0.0";
#endif

void tlog(const char *fmt, ...)
{
    char body[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(body, sizeof body, fmt, ap);
    va_end(ap);
    swofty::log("[trophy-cabinet %s] %s", kVersion, body);
}

} // namespace

SWOFTY_ON_LOAD
{
    tlog("loaded!");
}

SWOFTY_ADDON()
