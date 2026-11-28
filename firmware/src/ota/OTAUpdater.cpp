#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include "../utils/Logger.h"
#include <time.h>
#include <strings.h>

#include "../../include/certs/emqx_ca.h"
#include "OTAUpdater.h"

#include <ArduinoJson.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include "../../include/version.h"
#include "../../include/config.h"

namespace {

    constexpr unsigned int MAX_OTA_PAYLOAD_SIZE = 512;
    BearSSL::X509List otaTrustAnchor(EMQX_CA_CERT);

    constexpr size_t MAX_CHECKSUM_RESPONSE_SIZE = 256;
    constexpr size_t OTA_DOWNLOAD_BUFFER_SIZE = 512;
    constexpr unsigned long OTA_DOWNLOAD_TIMEOUT_MS = 15000;


    void setOTAError(
        char* destination,
        size_t destinationSize,
        const char* message
    ) {

        if (destination == nullptr || destinationSize == 0) {
            return;
        }

        strlcpy(destination, message, destinationSize);
    }


    bool parseSHA256Checksum(
        const String& response,
        char checksum[65]
    ) {

        if (response.length() < 64) {
            return false;
        }

        for (size_t i = 0; i < 64; ++i) {

            const char c = response[i];

            const bool isHex =
                (c >= '0' && c <= '9') ||
                (c >= 'a' && c <= 'f') ||
                (c >= 'A' && c <= 'F');

            if (!isHex) {
                return false;
            }

            checksum[i] = c;
        }

        checksum[64] = '\0';

        return true;
    }


    void convertHashToHex(
        const unsigned char* hash,
        char output[65]
    ) {

        static const char HEX_DIGITS[] = "0123456789abcdef";

        for (size_t i = 0; i < 32; ++i) {

            output[i * 2] =
                HEX_DIGITS[(hash[i] >> 4) & 0x0F];

            output[i * 2 + 1] =
                HEX_DIGITS[hash[i] & 0x0F];
        }

        output[64] = '\0';
    }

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

        strlcpy(
        result.firmwareUrl,
        firmwareUrl,
        sizeof(result.firmwareUrl)
    );

    strlcpy(
        result.checksumUrl,
        checksumUrl,
        sizeof(result.checksumUrl)
    );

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

bool OTAUpdater::verifyReleaseAssets(
    const char* firmwareUrl,
    const char* checksumUrl,
    char* errorMessage,
    size_t errorMessageSize
) const {

    setOTAError(
        errorMessage,
        errorMessageSize,
        "OTA verification failed"
    );

    if (
        firmwareUrl == nullptr ||
        checksumUrl == nullptr ||
        errorMessage == nullptr ||
        errorMessageSize == 0
    ) {
        return false;
    }

    if (
        !isValidReleaseUrl(firmwareUrl) ||
        !isValidReleaseUrl(checksumUrl)
    ) {

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Unapproved OTA release URL"
        );

        return false;
    }


    // Check that the system clock is synchronized.
    if (time(nullptr) < 1700000000) {

        setOTAError(
            errorMessage,
            errorMessageSize,
            "System time is not synchronized"
        );

        return false;
    }


    BearSSL::WiFiClientSecure secureClient;

    secureClient.setTrustAnchors(&otaTrustAnchor);


    // -------------------------------------------------
    // 1. Download and parse the SHA-256 checksum.
    // -------------------------------------------------

    Logger::info("Downloading firmware checksum");

    HTTPClient checksumHttp;

    checksumHttp.setFollowRedirects(
        HTTPC_STRICT_FOLLOW_REDIRECTS
    );

    checksumHttp.setRedirectLimit(5);

    checksumHttp.setTimeout(OTA_DOWNLOAD_TIMEOUT_MS);

    if (!checksumHttp.begin(secureClient, checksumUrl)) {

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Failed to initialize checksum HTTPS request"
        );

        return false;
    }

    const int checksumStatus = checksumHttp.GET();

    if (checksumStatus != HTTP_CODE_OK) {

        checksumHttp.end();

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Checksum download failed"
        );

        return false;
    }

    const int checksumLength = checksumHttp.getSize();

    if (
        checksumLength <= 0 ||
        static_cast<size_t>(checksumLength) >
            MAX_CHECKSUM_RESPONSE_SIZE
    ) {

        checksumHttp.end();

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Invalid checksum response size"
        );

        return false;
    }

    String checksumResponse = checksumHttp.getString();

    checksumHttp.end();

    char expectedChecksum[65];

    if (
        !parseSHA256Checksum(
            checksumResponse,
            expectedChecksum
        )
    ) {

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Invalid SHA-256 checksum format"
        );

        return false;
    }

    Logger::info("Firmware checksum downloaded");


    // -------------------------------------------------
    // 2. Download firmware and calculate SHA-256.
    // -------------------------------------------------

    Logger::info("Starting firmware download");

    HTTPClient firmwareHttp;

    firmwareHttp.setFollowRedirects(
        HTTPC_STRICT_FOLLOW_REDIRECTS
    );

    firmwareHttp.setRedirectLimit(5);

    firmwareHttp.setTimeout(OTA_DOWNLOAD_TIMEOUT_MS);

    if (!firmwareHttp.begin(secureClient, firmwareUrl)) {

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Failed to initialize firmware HTTPS request"
        );

        return false;
    }

    const int firmwareStatus = firmwareHttp.GET();

    if (firmwareStatus != HTTP_CODE_OK) {

        firmwareHttp.end();

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Firmware download failed"
        );

        return false;
    }

    const int firmwareSize = firmwareHttp.getSize();

    if (
        firmwareSize <= 0 ||
        static_cast<uint32_t>(firmwareSize) >
            ESP.getFreeSketchSpace()
    ) {

        firmwareHttp.end();

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Invalid firmware size"
        );

        return false;
    }

    Logger::info("Firmware download started");

    BearSSL::HashSHA256 downloadHash;

    downloadHash.begin();

    WiFiClient* stream = firmwareHttp.getStreamPtr();

    uint8_t buffer[OTA_DOWNLOAD_BUFFER_SIZE];

    uint32_t downloadedBytes = 0;

    unsigned long lastDataTime = millis();

    while (
        downloadedBytes < static_cast<uint32_t>(firmwareSize)
    ) {

        const size_t availableBytes = stream->available();

        if (availableBytes > 0) {

            const size_t remainingBytes =
                static_cast<uint32_t>(firmwareSize) -
                downloadedBytes;

            const size_t bytesToRead = min(
                availableBytes,
                min(
                    sizeof(buffer),
                    remainingBytes
                )
            );

            const size_t bytesRead = stream->readBytes(
                buffer,
                bytesToRead
            );

            if (bytesRead == 0) {
                break;
            }

            downloadHash.add(
                buffer,
                static_cast<uint32_t>(bytesRead)
            );

            downloadedBytes += bytesRead;

            lastDataTime = millis();

            yield();

        } else {

            if (
                !firmwareHttp.connected() &&
                !stream->available()
            ) {
                break;
            }

            if (
                millis() - lastDataTime >
                OTA_DOWNLOAD_TIMEOUT_MS
            ) {
                break;
            }

            delay(1);
            yield();
        }
    }

    firmwareHttp.end();

    if (
        downloadedBytes !=
        static_cast<uint32_t>(firmwareSize)
    ) {

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Firmware download incomplete"
        );

        return false;
    }


    // -------------------------------------------------
    // 3. Compare calculated and published SHA-256.
    // -------------------------------------------------

    downloadHash.end();

    const unsigned char* calculatedHash =
        static_cast<const unsigned char*>(
            downloadHash.hash()
        );

    char calculatedChecksum[65];

    convertHashToHex(
        calculatedHash,
        calculatedChecksum
    );

    if (
        strcasecmp(
            calculatedChecksum,
            expectedChecksum
        ) != 0
    ) {

        setOTAError(
            errorMessage,
            errorMessageSize,
            "Firmware SHA-256 checksum mismatch"
        );

        Logger::error("Firmware checksum verification failed");

        return false;
    }

    Logger::info("Firmware SHA-256 checksum verified");

    setOTAError(
        errorMessage,
        errorMessageSize,
        "Firmware download and checksum verification successful"
    );

    return true;
}