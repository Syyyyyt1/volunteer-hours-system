#pragma once

#include <iomanip>
#include <sstream>
#include <string>

namespace vms {

// 统一把时长格式化为一位小数，例如 2 -> "2.0"。
inline std::string formatHours(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << value;
    return out.str();
}

} // namespace vms
