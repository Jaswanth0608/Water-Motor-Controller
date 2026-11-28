
#include "OTAUpdater.h"

#include <ArduinoJson.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include "../../include/version.h"
#include "../../include/secrets.h"

namespace {

    constexpr unsigned int MAX_OTA_PAYLOAD_SIZE = 512;

    // Parse MAJOR.MINOR.PATCH into three unsigned integers.
    bool parseVersion(
        const char* version,
        uint32_t components[3]
    ) {

        if (version == nullptr || version[0] == '\0') {
            return false;
        }

        const char* current = version;

        for (unsigned int i = 0; i < 3; ++i) {

            if (*current < '0' || *current > '9') {
                return false;
            }

            // Reject leading zeroes except for zero itself.
            if (
                *current == '0' &&
                current[1] >= '0' &&
                current[1] <= '9'
            ) {
                return false;
            }

            uint32_t value = 0;

            while (*current >= '0' && *current <= '9') {

                const uint32_t digit = *current - '0';

                // Prevent integer overflow.
                if (value > (UINT32_MAX - digit) / 10) {
                    return false;
                }

                value = value * 10 + digit;

                ++current;
            }

            components[i] = value;

            if (i < 2) {

                if (*current != '.') {
                    return false;
                }

                ++current;
            }
        }

        return *current == '\0';
    }


    // Check whether requested version is newer than installed firmware.
    bool isNewerVersion(const char* requestedVersion) {

        uint32_t requested[3];
        uint32_t current[3];

        if (
            !parseVersion(requestedVersion, requested) ||
            !parseVersion(FIRMWARE_VERSION, current)
        ) {
            return false;
        }

        for (unsigned int i = 0; i < 3; ++i) {

            if (requested[i] > current[i]) {
                return true;
            }

            if (requested[i] < current[i]) {
                return false;
            }
        }

        return false;
    }

}


OTAUpdater::CommandResult OTAUpdater::validateCommand(
    byte* payload,
    unsigned int length
) const {

    CommandResult result{};

    result.accepted = false;

    strncpy(
        result.status,
        "REJECTED",
        sizeof(result.status) - 1
    );

    strncpy(
        result.message,
        "OTA command rejected",
        sizeof(result.message) - 1
    );


    // Validate payload size.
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


    // Parse JSON.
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


    // Extract required fields.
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


    // Validate action.
    if (strcmp(action, "UPDATE") != 0) {

        strncpy(
            result.message,
            "Unsupported OTA action",
            sizeof(result.message) - 1
        );

        return result;
    }


    // Validate version length.
    if (
        strlen(version) == 0 ||
        strlen(version) >= sizeof(result.targetVersion)
    ) {

        strncpy(
            result.message,
            "Invalid firmware version format",
            sizeof(result.message) - 1
        );

        return result;
    }

    strncpy(
        result.targetVersion,
        version,
        sizeof(result.targetVersion) - 1
    );


    // Validate semantic version format.
    uint32_t requestedComponents[3];

    if (!parseVersion(version, requestedComponents)) {

        strncpy(
            result.message,
            "Invalid firmware version format",
            sizeof(result.message) - 1
        );

        return result;
    }


    // Reject same or older firmware versions.
    if (!isNewerVersion(version)) {

        strncpy(
            result.message,
            "Requested firmware version must be newer than installed version",
            sizeof(result.message) - 1
        );

        return result;
    }


    // Construct expected release asset URLs.
    char expectedFirmwareUrl[256];
    char expectedChecksumUrl[256];

    const int firmwareUrlLength = snprintf(
        expectedFirmwareUrl,
        sizeof(expectedFirmwareUrl),
        "%sv%s/firmware.bin",
        OTA_RELEASE_BASE_URL,
        version
    );

    const int checksumUrlLength = snprintf(
        expectedChecksumUrl,
        sizeof(expectedChecksumUrl),
        "%sv%s/firmware.bin.sha256",
        OTA_RELEASE_BASE_URL,
        version
    );

    if (
        firmwareUrlLength <= 0 ||
        static_cast<size_t>(firmwareUrlLength) >= sizeof(expectedFirmwareUrl) ||
        checksumUrlLength <= 0 ||
        static_cast<size_t>(checksumUrlLength) >= sizeof(expectedChecksumUrl)
    ) {

        strncpy(
            result.message,
            "Failed to construct expected release URLs",
            sizeof(result.message) - 1
        );

        return result;
    }


    // Validate exact repository, release tag and asset names.
    if (
        !isValidReleaseUrl(firmwareUrl) ||
        !isValidReleaseUrl(checksumUrl) ||
        strcmp(firmwareUrl, expectedFirmwareUrl) != 0 ||
        strcmp(checksumUrl, expectedChecksumUrl) != 0
    ) {

        strncpy(
            result.message,
            "Firmware URLs do not match the approved GitHub release",
            sizeof(result.message) - 1
        );

        return result;
    }


    // All metadata checks passed.
    result.accepted = true;

    strncpy(
        result.status,
        "VALIDATED",
        sizeof(result.status) - 1
    );

    strncpy(
        result.message,
        "OTA command validated; firmware installation is not implemented yet",
        sizeof(result.message) - 1
    );

    return result;
}


// Validate that URL belongs to the configured GitHub release repository.
bool OTAUpdater::isValidReleaseUrl(const char* url) const {

    if (url == nullptr) {
        return false;
    }

    const size_t baseLength = strlen(OTA_RELEASE_BASE_URL);

    if (strncmp(url, OTA_RELEASE_BASE_URL, baseLength) != 0) {
        return false;
    }

    return strstr(
        url + baseLength,
        "/firmware.bin"
    ) != nullptr;
}
