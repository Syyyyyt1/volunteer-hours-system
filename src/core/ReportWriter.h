#pragma once

#include "VolunteerService.h"

#include <filesystem>
#include <string>

namespace vms {

// 报表生成类：把统计结果整理成带 UTF-8 BOM 的 CSV，便于 Excel 直接打开。
class ReportWriter {
public:
    explicit ReportWriter(const VolunteerService& service);

    std::string buildCsv() const;
    void exportCsv(const std::filesystem::path& file) const;

private:
    const VolunteerService& service_;
    static std::string csvCell(const std::string& text);
};

} // namespace vms
