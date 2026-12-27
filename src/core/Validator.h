#pragma once

#include <cstddef>
#include <string>

namespace vms {

// 输入校验工具类：所有方法在数据非法时抛出 ValidationException。
class Validator {
public:
    static std::string trim(const std::string& text);
    static std::size_t utf8Length(const std::string& text);

    // 必填文本：不能为空、不能包含数据文件分隔符、长度受限。
    static std::string requireText(const std::string& raw,
                                   const std::string& field,
                                   std::size_t maxLength);
    // 选填文本（用于记录备注），空字符串合法。
    static std::string optionalText(const std::string& raw,
                                    const std::string& field,
                                    std::size_t maxLength);

    static std::string studentNo(const std::string& raw);
    static std::string phone(const std::string& raw);
    static std::string date(const std::string& raw,
                            const std::string& field = u8"日期");
    static std::string category(const std::string& raw);
    static double hours(const std::string& raw);
    static int capacity(const std::string& raw);

private:
    static void ensureNoSeparator(const std::string& text,
                                  const std::string& field);
    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
};

} // namespace vms
