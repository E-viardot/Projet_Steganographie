#pragma once

#include <cstdint>
#include <string>
#include <vector>

class Message
{
private:
    std::string text;
    std::string key;

public:
    Message() = default;
    Message(const std::string& msg_text, const std::string& xor_key);

    void setText(const std::string& msg_text);
    void setKey(const std::string& xor_key);
    const std::string& getText() const;
    const std::string& getKey() const;

    static bool GetBit(std::uint8_t value, unsigned int index);
    static std::uint8_t SetBit(std::uint8_t value, unsigned int index);
    static std::uint8_t ClearBit(std::uint8_t value, unsigned int index);

    static void displayTestBits();
};
