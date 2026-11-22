#include "Encoder.h"
#include <cstdint>
#include <vector>

namespace
{
	// Format du payload :
	// [0..3] : "STEG"
	// [4]    : flag chiffrement (0 = clair, 1 = XOR avec cle)
	// [5..8] : longueur du message (uint32 little-endian)
	// [9..]  : octets du message

	void AppendU32(std::vector<std::uint8_t>& buf, std::uint32_t v)
	{
		buf.push_back(static_cast<std::uint8_t>(v & 0xFFu));
		buf.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
		buf.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFFu));
		buf.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFFu));
	}

	std::uint32_t ReadPayloadU32(const std::uint8_t* p)
	{
		return static_cast<std::uint32_t>(p[0]) |
			(static_cast<std::uint32_t>(p[1]) << 8) |
			(static_cast<std::uint32_t>(p[2]) << 16) |
			(static_cast<std::uint32_t>(p[3]) << 24);
	}

	void XorBuffer(std::uint8_t* data, std::size_t len, const std::string& key)
	{
		if (key.empty()) return;
		for (std::size_t i = 0; i < len; ++i)
		{
			data[i] = static_cast<std::uint8_t>(
				data[i] ^ static_cast<std::uint8_t>(key[i % key.size()]));
		}
	}

	std::uint8_t ReadByteLSB(const Image& image, std::size_t& bit_cursor)
	{
		std::uint8_t byte = 0;
		for (int b = 0; b < 8; ++b)
		{
			std::size_t idx = ComponentIndex(image, bit_cursor++);
			std::uint8_t bit = static_cast<std::uint8_t>(image.pixel[idx] & 1u);
			byte = static_cast<std::uint8_t>(byte | (bit << b));
		}
		return byte;
	}

	void WriteByteLSB(Image& image, std::size_t& bit_cursor, std::uint8_t byte)
	{
		for (int b = 0; b < 8; ++b)
		{
			std::size_t idx = ComponentIndex(image, bit_cursor++);
			std::uint8_t bit = static_cast<std::uint8_t>((byte >> b) & 1u);
			image.pixel[idx] = static_cast<std::uint8_t>((image.pixel[idx] & ~1u) | bit);
		}
	}
}

bool EncodeMessage(Image& image, const std::string& text, const std::string& key, std::string& error)
{
	if (text.empty())
	{
		error = "Message cannot be empty";
		return false;
	}

	std::vector<std::uint8_t> msg_bytes(text.begin(), text.end());
	std::uint8_t encrypted_flag = key.empty() ? 0u : 1u;
	XorBuffer(msg_bytes.data(), msg_bytes.size(), key);

	std::vector<std::uint8_t> payload;
	payload.reserve(9u + msg_bytes.size());
	payload.push_back('S');
	payload.push_back('T');
	payload.push_back('E');
	payload.push_back('G');
	payload.push_back(encrypted_flag);
	AppendU32(payload, static_cast<std::uint32_t>(msg_bytes.size()));
	payload.insert(payload.end(), msg_bytes.begin(), msg_bytes.end());

	std::size_t needed_bits = payload.size() * 8u;
	if (needed_bits > ComponentCount(image))
	{
		error = "Image too small for message";
		return false;
	}

	std::size_t bit_cursor = 0;
	for (std::uint8_t byte : payload)
	{
		WriteByteLSB(image, bit_cursor, byte);
	}

	return true;
}

bool DecodeMessage(const Image& image, const std::string& key, std::string& out_text, std::string& error)
{
	std::size_t total_bits = ComponentCount(image);
	if (total_bits < 9u * 8u)
	{
		error = "Image too small to contain header";
		return false;
	}

	std::size_t bit_cursor = 0;
	std::uint8_t hdr[9];
	for (int i = 0; i < 9; ++i)
	{
		hdr[i] = ReadByteLSB(image, bit_cursor);
	}

	if (hdr[0] != 'S' || hdr[1] != 'T' || hdr[2] != 'E' || hdr[3] != 'G')
	{
		error = "No STEG signature found";
		return false;
	}

	std::uint8_t encrypted_flag = hdr[4];
	std::uint32_t msg_len = ReadPayloadU32(hdr + 5);

	if (msg_len == 0 || (9u + static_cast<std::size_t>(msg_len)) * 8u > total_bits)
	{
		error = "Invalid embedded message length";
		return false;
	}

	std::vector<std::uint8_t> msg_bytes(msg_len);
	for (std::uint32_t i = 0; i < msg_len; ++i)
	{
		msg_bytes[i] = ReadByteLSB(image, bit_cursor);
	}

	if (encrypted_flag == 1u)
	{
		if (key.empty())
		{
			error = "Message is encrypted, a key is required";
			return false;
		}
		XorBuffer(msg_bytes.data(), msg_bytes.size(), key);
	}

	out_text.assign(msg_bytes.begin(), msg_bytes.end());
	return true;
}