
#include "OTAUpdater.h"

#include <ArduinoJson.h>
#include <string.h>

#include "../../include/version.h"

namespace {
    constexpr unsigned int MAX_OTA_PAYLOAD_SIZE = 512;
}

OTAUpdater::CommandResult OTAUpdater::validateCommand(
    byte* payload,
    unsigned int length
) const {

    CommandResult result{};

    result.accepted = false;
    strncpy(result.status, "REJECTED", sizeof(result.status) - 1);
    strncpy(
        result.message,
        "OTA command rejected",
        sizeof(result.message) - 1
    );

    if (
        payload == nullptr ||
        length == 0 ||
        length > MAX_OTA_PAYLOAD_SIZE
    ) {
        strncpy(
            result.message,
            "Invalid OTA payload size",
            sizeof(result.message) - 1
        );
        return result;
    }

    JsonDocument document;

    DeserializationError error = deserializeJson(
        document,
        payload,
        length
    );

    if (error) {
        strncpy(
            result.message,
            "Invalid OTA JSON payload",
            sizeof(result.message) - 1
        );
        return result;
    }

    JsonVariantConst actionValue = document["action"];
    JsonVariantConst versionValue = document["version"];
    JsonVariantConst firmwareUrlValue = document["firmware_url"];
    JsonVariantConst checksumUrlValue = document["checksum_url"];

    if (
        !actionValue.is<const char*>() ||
        !versionValue.is<const char*>() ||
        !firmwareUrlValue.is<const char*>() ||
        !checksumUrlValue.is<const char*>()
    ) {
        strncpy(
            result.message,
            "Missing or invalid OTA command fields",
            sizeof(result.message) - 1
        );
        return result;
    }

    const char* action = actionValue.as<const char*>();
    const char* version = versionValue.as<const char*>();
    const char* firmwareUrl = firmwareUrlValue.as<const char*>();
    const char* checksumUrl = checksumUrlValue.as<const char*>();

    strncpy(
        result.targetVersion,
        version,
        sizeof(result.targetVersion) - 1
    );

    if (strcmp(action, "UPDATE") != 0) {
        strncpy(
            result.message,
            "Unsupported OTA action",
            sizeof(result.message) - 1
        );
        return result;
    }

    if (!isValidVersion(version)) {
        strncpy(
            result.message,
            "Invalid firmware version format",
            sizeof(result.message) - 1
        );
        return result;
    }

    if (strcmp(version, FIRMWARE_VERSION) == 0) {
        strncpy(
            result.message,
            "Device already has this firmware version",
            sizeof(result.message) - 1
        );
        return result;
    }

    if (
        !isValidReleaseUrl(firmwareUrl) ||
        !isValidReleaseUrl(checksumUrl)
    ) {
        strncpy(
            result.message,
            "Firmware and checksum URLs must be HTTPS GitHub release URLs",
            sizeof(result.message) - 1
        );
        return result;
    }

    result.accepted = true;

    strncpy(
        result.status,
        "VALIDATED",
        sizeof(result.status) - 1
    );

    strncpy(
        result.message,
        "Command validated; firmware installation is not implemented yet",
        sizeof(result.message) - 1
    );

    return result;
}


bool OTAUpdater::isValidReleaseUrl(const char* url) const {

    if (url == nullptr) {
        return false;
    }

    // Only accept HTTPS GitHub release download URLs.
    if (strncmp(url, "https://github.com/", 19) != 0) {
        return false;
    }

    return strstr(url, "/releases/download/") != nullptr;
}


bool OTAUpdater::isValidVersion(const char* version) const {

    if (version == nullptr || version[0] == '\0') {
        return false;
    }

    // Accept numeric semantic versions in MAJOR.MINOR.PATCH format.
    unsigned int components = 0;
    bool digitFound = false;

    for (const char* current = version; ; ++current) {

        const char character = *current;

        if (character >= '0' && character <= '9') {
            digitFound = true;
            continue;
        }

        if (character == '.' && digitFound) {
            ++components;
            digitFound = false;
            continue;
        }

        if (character == '\0' && digitFound) {
            ++components;
            break;
        }

        return false;
    }

    return components == 3;
}
