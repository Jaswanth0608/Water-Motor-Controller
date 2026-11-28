
#pragma once

#include <Arduino.h>

class OTAUpdater {
public:

    struct CommandResult {

        bool accepted;

        char status[16];

        char targetVersion[32];

        char firmwareUrl[256];

        char checksumUrl[256];

        char message[128];
    };

    CommandResult validateCommand(
        byte* payload,
        unsigned int length
    ) const;

    bool verifyReleaseAssets(
        const char* firmwareUrl,
        const char* checksumUrl,
        char* errorMessage,
        size_t errorMessageSize
    ) const;

private:

    bool isValidReleaseUrl(const char* url) const;

    bool isValidVersion(const char* version) const;
};
