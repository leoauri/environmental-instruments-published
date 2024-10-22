#pragma once

#include <os/log.h>
#include <os/signpost.h>

class Logger {
public:
    static os_log_t getLogger() {
        static os_log_t logger = os_log_create("com.GoldenAudio.EnvironmentalInstruments", OS_LOG_CATEGORY_POINTS_OF_INTEREST);
        static bool first = true;
        if (first)
        {
            first = false;
            os_log(logger, "The logger has been instantiated.");
        }
        return logger;
    }

    static os_signpost_id_t createSignpost() {
        return os_signpost_id_generate(getLogger());
    }
};