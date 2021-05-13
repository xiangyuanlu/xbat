#pragma  once
#include <string>
#include <stdio.h>
#include <atomic>
#include "util.h"

#define hlog(level, ...) \
    do { \
            Logger::getLogger().logv(level, __FILE__, __LINE__, __func__, __VA_ARGS__); \
    } while(0)

#define htrace(...) hlog(Logger::LTRACE, __VA_ARGS__)
#define hdebug(...) hlog(Logger::LDEBUG, __VA_ARGS__)
#define hinfo(...) hlog(Logger::LINFO, __VA_ARGS__)
#define hwarn(...) hlog(Logger::LWARN, __VA_ARGS__)
#define hherror(...) hlog(Logger::LERROR, __VA_ARGS__)
#define hfatal(...) hlog(Logger::LFATAL, __VA_ARGS__)
#define hfatalif(b, ...) do { if((b)) { hlog(Logger::LFATAL, __VA_ARGS__); } } while (0)
#define hcheck(b, ...) do { if((b)) { hlog(Logger::LFATAL, __VA_ARGS__); } } while (0)
#define hexitif(b, ...) do { if ((b)) { hlog(Logger::LERROR, __VA_ARGS__); _exit(1); }} while(0)

#define setloglevel(l) Logger::getLogger().setLogLevel(l)
#define setlogfile(n) Logger::getLogger().setFileName(n)

namespace handy {

struct Logger: private noncopyable {
    enum LogLevel{LFATAL=0, LERROR, LUERR, LWARN, LINFO, LDEBUG, LTRACE, LALL};
    void logv(int level, const char* file, int line, const char* func, const char* fmt ...);
    static Logger& getLogger();
};

}

