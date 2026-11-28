
#pragma once

#include <Arduino.h>

// Public key used to verify signed OTA firmware.
// The corresponding private key must never be included in firmware.
static const char OTA_SIGNING_PUBLIC_KEY[] PROGMEM = R"EOF(
-----BEGIN PUBLIC KEY-----
MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAo7N8NjaPwQMh8ci3th6R
YstTN7oKfcuQBlPzKU0Ce1G09WRDn3yA3j0wQnNrO/4/qQMhXsdq2Cq6Uevy//lZ
sFiBJwUmeVCGr0fPmMjCPVeHX6DEXkbXwRd50CFj//eCESlGeXuVWh5rhz3IXSzc
kcUVdgKA3jfZeahqTFP56K38F3gRrChB9R1QNsr6opU2hLsIq8Tua5l5GeqWbr/P
wCqv2EsBn7d/rDkDDwTQigM+kOtVYbuVmVANe9tK1WC6N6BuRr/E94saggkS1Vxo
+6CX38ZhnvDgfAP2rWJ5j6i9eS2VzZjKAodyW0KIuvqNM9OMGfUYEJ3QUwWSUIXH
rwIDAQAB
-----END PUBLIC KEY-----
)EOF";
