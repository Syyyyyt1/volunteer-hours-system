#include "DataStore.h"

#include "Exceptions.h"
#include "Format.h"
#include "Validator.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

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

std::vector<std::string> splitFields(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = line.find('|', start);
        if (pos == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return fields;
}

std::string context(const std::filesystem::path& file, int lineNo) {
    return u8"数据文件 " + pathText(file) + u8" 第 " +
           std::to_string(lineNo) + u8" 行错误：";
}

} // namespace

DataStore::DataStore(std::filesystem::path dataDir)
    : dataDir_(std::move(dataDir)) {}

const std::filesystem::path& DataStore::dataDir() const noexcept {
    return dataDir_;
}

void DataStore::ensureDirectory() const {
    std::error_code ec;
    std::filesystem::create_directories(dataDir_, ec);
    if (ec || !std::filesystem::is_directory(dataDir_)) {
        throw FileException(u8"无法创建或访问数据目录：" + pathText(dataDir_));
    }
}

void DataStore::load(std::vector<Volunteer>& volunteers,
                     std::vector<Activity>& activities,
                     std::vector<ServiceRecord>& records) const {
    ensureDirectory();

    std::vector<Volunteer> newVolunteers;
    std::vector<Activity> newActivities;
    std::vector<ServiceRecord> newRecords;

    // ---------- 读取志愿者 ----------
    const auto volunteerFile = dataDir_ / "volunteers.txt";
    if (std::filesystem::exists(volunteerFile)) {
        std::ifstream in(volunteerFile, std::ios::binary);
        if (!in) {
            throw FileException(u8"无法打开数据文件：" +
                                pathText(volunteerFile));
        }
        std::unordered_set<std::string> ids;
        std::string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty() || line[0] == '#') {
                continue;
            }
            const std::string where = context(volunteerFile, lineNo);
            const auto f = splitFields(line);
            if (f.size() != 5) {
                throw FileException(where +
                                    u8"志愿者数据应有 5 个字段（编号|姓名|手机号|学号|专业）");
            }
            try {
                const std::string id =
                    Validator::requireText(f[0], u8"编号", 20);
                const std::string name =
                    Validator::requireText(f[1], u8"姓名", 20);
                const std::string phone = Validator::phone(f[2]);
                const std::string studentNo = Validator::studentNo(f[3]);
                const std::string major =
                    Validator::requireText(f[4], u8"专业", 30);
                if (!ids.insert(id).second) {
                    throw FileException(where + u8"编号 " + id + u8" 重复");
                }
                newVolunteers.emplace_back(id, name, phone, studentNo, major);
            } catch (const ValidationException& e) {
                throw FileException(where + e.what());
            }
        }
        if (in.bad()) {
            throw FileException(u8"读取数据文件失败：" +
                                pathText(volunteerFile));
        }
    }

    // ---------- 读取活动 ----------
    const auto activityFile = dataDir_ / "activities.txt";
    if (std::filesystem::exists(activityFile)) {
        std::ifstream in(activityFile, std::ios::binary);
        if (!in) {
            throw FileException(u8"无法打开数据文件：" +
                                pathText(activityFile));
        }
        std::unordered_set<std::string> ids;
        std::string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty() || line[0] == '#') {
                continue;
            }
            const std::string where = context(activityFile, lineNo);
            const auto f = splitFields(line);
            if (f.size() != 7) {
                throw FileException(
                    where +
                    u8"活动数据应有 7 个字段（编号|名称|类别|日期|地点|单人时长|人数上限）");
            }
            try {
                const std::string id =
                    Validator::requireText(f[0], u8"编号", 20);
                const std::string title =
                    Validator::requireText(f[1], u8"活动名称", 40);
                const std::string category = Validator::category(f[2]);
                const std::string date = Validator::date(f[3], u8"活动日期");
                const std::string place =
                    Validator::requireText(f[4], u8"活动地点", 40);
                const double hours = Validator::hours(f[5]);
                const int capacity = Validator::capacity(f[6]);
                if (!ids.insert(id).second) {
                    throw FileException(where + u8"编号 " + id + u8" 重复");
                }
                newActivities.emplace_back(id, title, category, date, place,
                                           hours, capacity);
            } catch (const ValidationException& e) {
                throw FileException(where + e.what());
            }
        }
        if (in.bad()) {
            throw FileException(u8"读取数据文件失败：" +
                                pathText(activityFile));
        }
    }

    // ---------- 读取时长记录 ----------
    const auto recordFile = dataDir_ / "records.txt";
    if (std::filesystem::exists(recordFile)) {
        std::ifstream in(recordFile, std::ios::binary);
        if (!in) {
            throw FileException(u8"无法打开数据文件：" +
                                pathText(recordFile));
        }
        std::unordered_set<std::string> ids;
        std::string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty() || line[0] == '#') {
                continue;
            }
            const std::string where = context(recordFile, lineNo);
            const auto f = splitFields(line);
            if (f.size() != 6) {
                throw FileException(
                    where +
                    u8"记录数据应有 6 个字段（编号|志愿者编号|活动编号|时长|日期|备注）");
            }
            try {
                const std::string id =
                    Validator::requireText(f[0], u8"编号", 20);
                const std::string volunteerId =
                    Validator::requireText(f[1], u8"志愿者编号", 20);
                const std::string activityId =
                    Validator::requireText(f[2], u8"活动编号", 20);
                const double hours = Validator::hours(f[3]);
                const std::string date = Validator::date(f[4], u8"服务日期");
                const std::string note =
                    Validator::optionalText(f[5], u8"备注", 80);
                if (!ids.insert(id).second) {
                    throw FileException(where + u8"编号 " + id + u8" 重复");
                }
                newRecords.emplace_back(id, volunteerId, activityId, hours,
                                        date, note);
            } catch (const ValidationException& e) {
                throw FileException(where + e.what());
            }
        }
        if (in.bad()) {
            throw FileException(u8"读取数据文件失败：" +
                                pathText(recordFile));
        }
    }

    volunteers = std::move(newVolunteers);
    activities = std::move(newActivities);
    records = std::move(newRecords);
}

void DataStore::save(const std::vector<Volunteer>& volunteers,
                     const std::vector<Activity>& activities,
                     const std::vector<ServiceRecord>& records) const {
    ensureDirectory();

    const auto writeProblem = [](const std::filesystem::path& file) {
        return FileException(u8"写入数据文件失败（文件可能被占用或没有权限）：" +
                             pathText(file));
    };

    // ---------- 保存志愿者 ----------
    const auto volunteerFile = dataDir_ / "volunteers.txt";
    {
        std::ofstream out(volunteerFile,
                          std::ios::binary | std::ios::trunc);
        if (!out) {
            throw writeProblem(volunteerFile);
        }
        out << u8"# 志愿时长管理系统 - 志愿者数据（UTF-8）\n";
        out << u8"# 格式：编号|姓名|手机号|学号|专业\n";
        for (const auto& v : volunteers) {
            out << v.id() << '|' << v.name() << '|' << v.phone() << '|'
                << v.studentNo() << '|' << v.major() << '\n';
        }
        out.flush();
        if (!out) {
            throw writeProblem(volunteerFile);
        }
    }

    // ---------- 保存活动 ----------
    const auto activityFile = dataDir_ / "activities.txt";
    {
        std::ofstream out(activityFile, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw writeProblem(activityFile);
        }
        out << u8"# 志愿时长管理系统 - 活动数据（UTF-8）\n";
        out << u8"# 格式：编号|名称|类别|日期|地点|单人时长|人数上限\n";
        for (const auto& a : activities) {
            out << a.id() << '|' << a.title() << '|' << a.category() << '|'
                << a.date() << '|' << a.place() << '|'
                << formatHours(a.hoursPerPerson()) << '|' << a.capacity()
                << '\n';
        }
        out.flush();
        if (!out) {
            throw writeProblem(activityFile);
        }
    }

    // ---------- 保存时长记录 ----------
    const auto recordFile = dataDir_ / "records.txt";
    {
        std::ofstream out(recordFile, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw writeProblem(recordFile);
        }
        out << u8"# 志愿时长管理系统 - 时长记录（UTF-8）\n";
        out << u8"# 格式：编号|志愿者编号|活动编号|时长|日期|备注\n";
        for (const auto& r : records) {
            out << r.id() << '|' << r.volunteerId() << '|'
                << r.activityId() << '|' << formatHours(r.hours()) << '|'
                << r.date() << '|' << r.note() << '\n';
        }
        out.flush();
        if (!out) {
            throw writeProblem(recordFile);
        }
    }
}

} // namespace vms
