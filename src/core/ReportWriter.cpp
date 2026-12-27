#include "ReportWriter.h"

#include "Exceptions.h"
#include "Format.h"

#include <ctime>
#include <fstream>
#include <sstream>

namespace vms {

namespace {

std::string pathText(const std::filesystem::path& path) {
#if defined(__cpp_lib_char8_t)
    const auto u8 = path.u8string();
    return std::string(u8.begin(), u8.end());
#else
    return path.u8string();
#endif
}

std::string nowText() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local);
    return buffer;
}

} // namespace

ReportWriter::ReportWriter(const VolunteerService& service)
    : service_(service) {}

std::string ReportWriter::csvCell(const std::string& text) {
    if (text.find_first_of(",\"\r\n") == std::string::npos) {
        return text;
    }
    std::string result = "\"";
    for (char ch : text) {
        if (ch == '"') {
            result += "\"\"";
        } else {
            result += ch;
        }
    }
    result += "\"";
    return result;
}

std::string ReportWriter::buildCsv() const {
    std::ostringstream out;
    out << "\xEF\xBB\xBF"; // UTF-8 BOM，Excel 打开中文不乱码
    out << u8"志愿时长管理系统 - 统计报表\n";
    out << u8"生成时间," << nowText() << "\n\n";

    out << u8"一、总体概览\n";
    out << u8"指标,数值\n";
    const auto& volunteers = service_.volunteers();
    const auto& activities = service_.activities();
    const auto& records = service_.records();
    out << u8"志愿者总数," << volunteers.size() << "\n";
    out << u8"活动总数," << activities.size() << "\n";
    out << u8"服务记录总数," << records.size() << "\n";
    out << u8"累计志愿时长（小时）," << formatHours(service_.totalHours())
        << "\n";
    const double average =
        volunteers.empty() ? 0.0
                           : service_.totalHours() /
                                 static_cast<double>(volunteers.size());
    out << u8"人均志愿时长（小时）," << formatHours(average) << "\n";
    const PopularActivity popular = service_.mostPopularActivity();
    out << u8"最受欢迎活动," << csvCell(popular.title) << "\n";
    out << u8"最受欢迎活动报名人数," << popular.count << "\n\n";

    out << u8"二、志愿者时长排行榜\n";
    out << u8"排名,编号,学号,姓名,手机号,专业,累计时长（小时）,记录数\n";
    int rank = 1;
    for (const auto& stat : service_.ranking()) {
        out << rank++ << ',' << csvCell(stat.volunteer.id()) << ','
            << csvCell(stat.volunteer.studentNo()) << ','
            << csvCell(stat.volunteer.name()) << ','
            << csvCell(stat.volunteer.phone()) << ','
            << csvCell(stat.volunteer.major()) << ','
            << formatHours(stat.totalHours) << ','
            << stat.recordCount << "\n";
    }
    out << "\n";

    out << u8"三、活动报名情况\n";
    out << u8"活动编号,活动名称,类别,日期,地点,单人时长（小时）,人数上限,已报名人数,剩余名额\n";
    for (const auto& a : activities) {
        const int enrolled = service_.enrolledCount(a.id());
        out << csvCell(a.id()) << ',' << csvCell(a.title()) << ','
            << csvCell(a.category()) << ',' << csvCell(a.date()) << ','
            << csvCell(a.place()) << ','
            << formatHours(a.hoursPerPerson()) << ',' << a.capacity() << ','
            << enrolled << ',' << (a.capacity() - enrolled) << "\n";
    }
    return out.str();
}

void ReportWriter::exportCsv(const std::filesystem::path& file) const {
    const auto parent = file.parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            throw FileException(u8"无法创建报表所在目录：" +
                                pathText(parent));
        }
    }
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw FileException(u8"无法创建报表文件：" + pathText(file));
    }
    out << buildCsv();
    out.flush();
    if (!out) {
        throw FileException(u8"写入报表文件失败：" + pathText(file));
    }
}

} // namespace vms
