#include "Message.h"
#include <iostream>

Message::Message(const std::string& msg_text, const std::string& xor_key)
    : text(msg_text), key(xor_key)
{
}

void Message::setText(const std::string& msg_text)
{
    text = msg_text;
}

void Message::setKey(const std::string& xor_key)
{
    key = xor_key;
}

const std::string& Message::getText() const
{
    return text;
}

const std::string& Message::getKey() const
{
    return key;
}

bool Message::GetBit(std::uint8_t value, unsigned int index)
{
    return ((value >> index) & 1u) != 0u;
}

std::uint8_t Message::SetBit(std::uint8_t value, unsigned int index)
{
    return static_cast<std::uint8_t>(value | (1u << index));
}

std::uint8_t Message::ClearBit(std::uint8_t value, unsigned int index)
{
    return static_cast<std::uint8_t>(value & ~(1u << index));
}

void Message::displayTestBits()
{
    std::vector<std::uint8_t> message_bytes = { 't', 'e', 's', 't' };

    for (std::uint8_t val : message_bytes)
    {
        std::cout << static_cast<char>(val) << " : ";
        for (int i = 7; i >= 0; --i)
        {
            std::cout << (GetBit(val, static_cast<unsigned int>(i)) ? '1' : '0');
        }
        std::cout << '\n';
    }
}