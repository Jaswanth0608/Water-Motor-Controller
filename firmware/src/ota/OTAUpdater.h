
#pragma once

#include <Arduino.h>

class OTAUpdater {
public:
    struct CommandResult {
        bool accepted;
        char status[16];
        char targetVersion[32];
        char message[128];
    };

    CommandResult validateCommand(
        byte* payload,
        unsigned int length
    ) const;

private:
    bool isValidReleaseUrl(const char* url) const;
    bool isValidVersion(const char* version) const;
};
