
import argparse
import struct
from pathlib import Path

from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding, rsa


def sign_firmware(private_key_path, input_path, output_path):
    private_key_data = Path(private_key_path).read_bytes()

    private_key = serialization.load_pem_private_key(
        private_key_data,
        password=None,
    )

    if not isinstance(private_key, rsa.RSAPrivateKey):
        raise ValueError("The signing key must be an RSA private key")

    if private_key.key_size != 2048:
        raise ValueError("Expected an RSA-2048 private key")

    firmware = Path(input_path).read_bytes()

    if not firmware:
        raise ValueError("Firmware binary is empty")

    # Sign the original firmware using RSA PKCS#1 v1.5 and SHA-256.
    signature = private_key.sign(
        firmware,
        padding.PKCS1v15(),
        hashes.SHA256(),
    )

    # Verify the signature before creating the output.
    private_key.public_key().verify(
        signature,
        firmware,
        padding.PKCS1v15(),
        hashes.SHA256(),
    )

    # ESP8266 signed format:
    # firmware + signature + uint32 signature length (little-endian).
    signed_firmware = (
        firmware
        + signature
        + struct.pack("<I", len(signature))
    )

    output = Path(output_path)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(signed_firmware)

    print("Firmware signing successful.")
    print(f"Original size: {len(firmware)} bytes")
    print(f"Signature size: {len(signature)} bytes")
    print(f"Signed size: {len(signed_firmware)} bytes")
    print(f"Output: {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()

    parser.add_argument("--private-key", required=True)
    parser.add_argument("--input", required=True)
    parser.add_argument("--output", required=True)

    args = parser.parse_args()

    sign_firmware(
        args.private_key,
        args.input,
        args.output,
    )
