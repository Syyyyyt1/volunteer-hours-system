#include "Validator.h"

#include "Exceptions.h"

#include <cctype>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace vms {

namespace {

bool isAsciiDigit(char ch) {
    return ch >= '0' && ch <= '9';
}

} // namespace

std::string Validator::trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    auto isSpace = [](unsigned char ch) {
        return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
               ch == '\f' || ch == '\v';
    };
    while (begin < end && isSpace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    while (end > begin && isSpace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

std::size_t Validator::utf8Length(const std::string& text) {
    std::size_t count = 0;
    for (unsigned char ch : text) {
        // 跳过 UTF-8 续字节（10xxxxxx），其余字节都是一个新字符的开头。
        if ((ch & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

void Validator::ensureNoSeparator(const std::string& text,
                                  const std::string& field) {
    for (char ch : text) {
        if (ch == '|' || ch == '\r' || ch == '\n' || ch == '\0') {
            throw ValidationException(field +
                                      u8"不能包含竖线 |、换行符或空字符");
        }
    }
}

std::string Validator::requireText(const std::string& raw,
                                   const std::string& field,
                                   std::size_t maxLength) {
    std::string text = trim(raw);
    if (text.empty()) {
        throw ValidationException(field + u8"不能为空");
    }
    ensureNoSeparator(text, field);
    if (utf8Length(text) > maxLength) {
        throw ValidationException(field + u8"不能超过 " +
                                  std::to_string(maxLength) + u8" 个字符");
    }
    return text;
}

std::string Validator::optionalText(const std::string& raw,
                                    const std::string& field,
                                    std::size_t maxLength) {
    std::string text = trim(raw);
    if (text.empty()) {
        return {};
    }
    ensureNoSeparator(text, field);
    if (utf8Length(text) > maxLength) {
        throw ValidationException(field + u8"不能超过 " +
                                  std::to_string(maxLength) + u8" 个字符");
    }
    return text;
}

std::string Validator::studentNo(const std::string& raw) {
    std::string text = trim(raw);
    if (text.empty()) {
        throw ValidationException(u8"学号不能为空");
    }
    if (text.size() < 4 || text.size() > 20) {
        throw ValidationException(u8"学号长度应为 4 ~ 20 位字母或数字");
    }
    for (char ch : text) {
        if (!std::isalnum(static_cast<unsigned char>(ch))) {
            throw ValidationException(u8"学号只能包含字母和数字");
        }
    }
    for (char& ch : text) {
        ch = static_cast<char>(
            std::toupper(static_cast<unsigned char>(ch)));
    }
    return text;
}

std::string Validator::phone(const std::string& raw) {
    std::string text = trim(raw);
    if (text.size() != 11 || text[0] != '1') {
        throw ValidationException(u8"手机号应为以 1 开头的 11 位数字");
    }
    for (char ch : text) {
        if (!isAsciiDigit(ch)) {
            throw ValidationException(u8"手机号应为以 1 开头的 11 位数字");
        }
    }
    return text;
}

bool Validator::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int Validator::daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month - 1];
}

std::string Validator::date(const std::string& raw, const std::string& field) {
    std::string text = trim(raw);
    bool shapeOk = text.size() == 10 && text[4] == '-' && text[7] == '-';
    for (std::size_t i = 0; shapeOk && i < text.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!isAsciiDigit(text[i])) {
            shapeOk = false;
        }
    }
    if (!shapeOk) {
        throw ValidationException(field +
                                  u8"格式应为 YYYY-MM-DD，例如 2026-11-10");
    }
    int year = std::stoi(text.substr(0, 4));
    int month = std::stoi(text.substr(5, 2));
    int day = std::stoi(text.substr(8, 2));
    if (year < 2000 || year > 2100 || month < 1 || month > 12 ||
        day < 1 || day > daysInMonth(year, month)) {
        throw ValidationException(field + u8"不是真实存在的日期");
    }
    return text;
}

std::string Validator::category(const std::string& raw) {
    std::string text = trim(raw);
    if (text != u8"校内" && text != u8"校外") {
        throw ValidationException(u8"活动类别只能为“校内”或“校外”");
    }
    return text;
}

double Validator::hours(const std::string& raw) {
    std::string text = trim(raw);
    if (text.empty()) {
        throw ValidationException(u8"单人时长不能为空");
    }
    double value = 0.0;
    try {
        std::size_t used = 0;
        value = std::stod(text, &used);
        if (used != text.size()) {
            throw std::invalid_argument("trailing characters");
        }
    } catch (const std::exception&) {
        throw ValidationException(u8"单人时长必须是数字，例如 2 或 2.5");
    }
    if (!std::isfinite(value) || value < 0.5 || value > 24.0 ||
        std::fabs(value * 2.0 - std::round(value * 2.0)) > 1e-9) {
        throw ValidationException(
            u8"单人时长应在 0.5 ~ 24 小时之间，且为 0.5 的倍数");
    }
    return std::round(value * 2.0) / 2.0;
}

int Validator::capacity(const std::string& raw) {
    std::string text = trim(raw);
    if (text.empty() || text.size() > 3) {
        throw ValidationException(u8"人数上限应为 1 ~ 500 的整数");
    }
    for (char ch : text) {
        if (!isAsciiDigit(ch)) {
            throw ValidationException(u8"人数上限应为 1 ~ 500 的整数");
        }
    }
    int value = 0;
    try {
        value = std::stoi(text);
    } catch (const std::exception&) {
        throw ValidationException(u8"人数上限应为 1 ~ 500 的整数");
    }
    if (value < 1 || value > 500) {
        throw ValidationException(u8"人数上限应为 1 ~ 500 的整数");
    }
    return value;
}

} // namespace vms
