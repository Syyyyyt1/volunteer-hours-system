#include "VolunteerService.h"

#include "Exceptions.h"
#include "Validator.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace vms {

VolunteerService::VolunteerService(DataStore store)
    : store_(std::move(store)) {}

void VolunteerService::load() {
    std::vector<Volunteer> newVolunteers;
    std::vector<Activity> newActivities;
    std::vector<ServiceRecord> newRecords;
    store_.load(newVolunteers, newActivities, newRecords);

    // 校验学号唯一。
    std::unordered_set<std::string> studentNos;
    for (const auto& v : newVolunteers) {
        if (!studentNos.insert(v.studentNo()).second) {
            throw FileException(u8"数据文件不一致：学号 " + v.studentNo() +
                                u8" 重复出现");
        }
    }

    // 校验记录引用的志愿者、活动均存在。
    std::unordered_map<std::string, const Activity*> activityById;
    std::unordered_map<std::string, int> enrolled;
    for (const auto& a : newActivities) {
        activityById.emplace(a.id(), &a);
    }
    std::unordered_set<std::string> volunteerIds;
    for (const auto& v : newVolunteers) {
        volunteerIds.insert(v.id());
    }
    std::unordered_set<std::string> pairs;
    for (const auto& r : newRecords) {
        if (volunteerIds.find(r.volunteerId()) == volunteerIds.end()) {
            throw FileException(u8"数据文件不一致：记录 " + r.id() +
                                u8" 引用了不存在的志愿者 " + r.volunteerId());
        }
        if (activityById.find(r.activityId()) == activityById.end()) {
            throw FileException(u8"数据文件不一致：记录 " + r.id() +
                                u8" 引用了不存在的活动 " + r.activityId());
        }
        if (!pairs.insert(r.volunteerId() + "#" + r.activityId()).second) {
            throw FileException(u8"数据文件不一致：志愿者 " +
                                r.volunteerId() + u8" 重复报名活动 " +
                                r.activityId());
        }
        ++enrolled[r.activityId()];
    }
    for (const auto& a : newActivities) {
        if (enrolled[a.id()] > a.capacity()) {
            throw FileException(u8"数据文件不一致：活动 " + a.id() +
                                u8" 的报名人数超过人数上限");
        }
    }

    volunteers_.swap(newVolunteers);
    activities_.swap(newActivities);
    records_.swap(newRecords);
}

void VolunteerService::save() const {
    store_.save(volunteers_, activities_, records_);
}

const std::filesystem::path& VolunteerService::dataDir() const noexcept {
    return store_.dataDir();
}

const std::vector<Volunteer>& VolunteerService::volunteers() const noexcept {
    return volunteers_;
}

const std::vector<Activity>& VolunteerService::activities() const noexcept {
    return activities_;
}

const std::vector<ServiceRecord>& VolunteerService::records() const noexcept {
    return records_;
}

const Volunteer& VolunteerService::volunteerAt(std::size_t index) const {
    if (index >= volunteers_.size()) {
        throw OutOfRangeException(u8"志愿者列表下标越界");
    }
    return volunteers_[index];
}

const Activity& VolunteerService::activityAt(std::size_t index) const {
    if (index >= activities_.size()) {
        throw OutOfRangeException(u8"活动列表下标越界");
    }
    return activities_[index];
}

const ServiceRecord& VolunteerService::recordAt(std::size_t index) const {
    if (index >= records_.size()) {
        throw OutOfRangeException(u8"时长记录列表下标越界");
    }
    return records_[index];
}

std::size_t VolunteerService::volunteerIndex(const std::string& id) const {
    for (std::size_t i = 0; i < volunteers_.size(); ++i) {
        if (volunteers_[i].id() == id) {
            return i;
        }
    }
    throw NotFoundException(u8"未找到编号为 " + id + u8" 的志愿者");
}

std::size_t VolunteerService::activityIndex(const std::string& id) const {
    for (std::size_t i = 0; i < activities_.size(); ++i) {
        if (activities_[i].id() == id) {
            return i;
        }
    }
    throw NotFoundException(u8"未找到编号为 " + id + u8" 的活动");
}

std::size_t VolunteerService::recordIndex(const std::string& id) const {
    for (std::size_t i = 0; i < records_.size(); ++i) {
        if (records_[i].id() == id) {
            return i;
        }
    }
    throw NotFoundException(u8"未找到编号为 " + id + u8" 的时长记录");
}

std::string VolunteerService::nextId(const std::string& prefix,
                                     const std::vector<std::string>& existing) {
    int maxNumber = 0;
    for (const auto& id : existing) {
        if (id.size() <= prefix.size() ||
            id.compare(0, prefix.size(), prefix) != 0) {
            continue;
        }
        const std::string tail = id.substr(prefix.size());
        bool digits = !tail.empty();
        for (char ch : tail) {
            if (ch < '0' || ch > '9') {
                digits = false;
                break;
            }
        }
        if (!digits) {
            continue;
        }
        try {
            maxNumber = std::max(maxNumber, std::stoi(tail));
        } catch (const std::exception&) {
            // 数字过长时忽略该编号，不影响正常运行。
        }
    }
    std::ostringstream out;
    out << prefix << std::setw(3) << std::setfill('0') << (maxNumber + 1);
    return out.str();
}

std::string VolunteerService::addVolunteer(const std::string& studentNo,
                                           const std::string& name,
                                           const std::string& phone,
                                           const std::string& major) {
    const std::string cleanStudentNo = Validator::studentNo(studentNo);
    const std::string cleanName =
        Validator::requireText(name, u8"姓名", 20);
    const std::string cleanPhone = Validator::phone(phone);
    const std::string cleanMajor =
        Validator::requireText(major, u8"专业", 30);

    for (const auto& v : volunteers_) {
        if (v.studentNo() == cleanStudentNo) {
            throw ValidationException(u8"学号 " + cleanStudentNo +
                                      u8" 已存在，不能重复添加");
        }
    }

    std::vector<std::string> ids;
    ids.reserve(volunteers_.size());
    for (const auto& v : volunteers_) {
        ids.push_back(v.id());
    }
    const std::string id = nextId("V", ids);
    volunteers_.emplace_back(id, cleanName, cleanPhone, cleanStudentNo,
                             cleanMajor);
    return id;
}

void VolunteerService::updateVolunteer(const std::string& id,
                                       const std::string& studentNo,
                                       const std::string& name,
                                       const std::string& phone,
                                       const std::string& major) {
    const std::size_t index = volunteerIndex(id);
    const std::string cleanStudentNo = Validator::studentNo(studentNo);
    const std::string cleanName =
        Validator::requireText(name, u8"姓名", 20);
    const std::string cleanPhone = Validator::phone(phone);
    const std::string cleanMajor =
        Validator::requireText(major, u8"专业", 30);

    for (const auto& v : volunteers_) {
        if (v.id() != id && v.studentNo() == cleanStudentNo) {
            throw ValidationException(u8"学号 " + cleanStudentNo +
                                      u8" 已被其他志愿者使用");
        }
    }
    volunteers_[index] =
        Volunteer(id, cleanName, cleanPhone, cleanStudentNo, cleanMajor);
}

void VolunteerService::removeVolunteer(const std::string& id) {
    const std::size_t index = volunteerIndex(id);
    records_.erase(std::remove_if(records_.begin(), records_.end(),
                                  [&id](const ServiceRecord& r) {
                                      return r.volunteerId() == id;
                                  }),
                   records_.end());
    volunteers_.erase(volunteers_.begin() +
                      static_cast<std::ptrdiff_t>(index));
}

const Volunteer& VolunteerService::findVolunteer(
    const std::string& id) const {
    return volunteers_[volunteerIndex(id)];
}

std::string VolunteerService::addActivity(
    const std::string& title, const std::string& category,
    const std::string& date, const std::string& place,
    const std::string& hoursPerPerson, const std::string& capacity) {
    const std::string cleanTitle =
        Validator::requireText(title, u8"活动名称", 40);
    const std::string cleanCategory = Validator::category(category);
    const std::string cleanDate = Validator::date(date, u8"活动日期");
    const std::string cleanPlace =
        Validator::requireText(place, u8"活动地点", 40);
    const double cleanHours = Validator::hours(hoursPerPerson);
    const int cleanCapacity = Validator::capacity(capacity);

    std::vector<std::string> ids;
    ids.reserve(activities_.size());
    for (const auto& a : activities_) {
        ids.push_back(a.id());
    }
    const std::string id = nextId("A", ids);
    activities_.emplace_back(id, cleanTitle, cleanCategory, cleanDate,
                             cleanPlace, cleanHours, cleanCapacity);
    return id;
}

void VolunteerService::updateActivity(
    const std::string& id, const std::string& title,
    const std::string& category, const std::string& date,
    const std::string& place, const std::string& hoursPerPerson,
    const std::string& capacity) {
    const std::size_t index = activityIndex(id);
    const std::string cleanTitle =
        Validator::requireText(title, u8"活动名称", 40);
    const std::string cleanCategory = Validator::category(category);
    const std::string cleanDate = Validator::date(date, u8"活动日期");
    const std::string cleanPlace =
        Validator::requireText(place, u8"活动地点", 40);
    const double cleanHours = Validator::hours(hoursPerPerson);
    const int cleanCapacity = Validator::capacity(capacity);

    const int enrolled = enrolledCount(id);
    if (cleanCapacity < enrolled) {
        throw ValidationException(
            u8"人数上限不能小于当前已报名人数（" +
            std::to_string(enrolled) + u8" 人）");
    }

    activities_[index] =
        Activity(id, cleanTitle, cleanCategory, cleanDate, cleanPlace,
                 cleanHours, cleanCapacity);

    // 时长与日期由活动统一维护，已有记录同步更新。
    for (auto& r : records_) {
        if (r.activityId() == id) {
            r = ServiceRecord(r.id(), r.volunteerId(), r.activityId(),
                              cleanHours, cleanDate, r.note());
        }
    }
}

void VolunteerService::removeActivity(const std::string& id) {
    const std::size_t index = activityIndex(id);
    records_.erase(std::remove_if(records_.begin(), records_.end(),
                                  [&id](const ServiceRecord& r) {
                                      return r.activityId() == id;
                                  }),
                   records_.end());
    activities_.erase(activities_.begin() +
                      static_cast<std::ptrdiff_t>(index));
}

const Activity& VolunteerService::findActivity(const std::string& id) const {
    return activities_[activityIndex(id)];
}

int VolunteerService::enrolledCount(const std::string& activityId) const {
    int count = 0;
    for (const auto& r : records_) {
        if (r.activityId() == activityId) {
            ++count;
        }
    }
    return count;
}

std::string VolunteerService::addRecord(const std::string& volunteerId,
                                        const std::string& activityId,
                                        const std::string& note) {
    const std::size_t vIndex = volunteerIndex(volunteerId);
    const std::size_t aIndex = activityIndex(activityId);
    const Volunteer& volunteer = volunteers_[vIndex];
    const Activity& activity = activities_[aIndex];
    const std::string cleanNote =
        Validator::optionalText(note, u8"备注", 80);

    for (const auto& r : records_) {
        if (r.volunteerId() == volunteerId &&
            r.activityId() == activityId) {
            throw ValidationException(u8"志愿者 " + volunteer.name() +
                                      u8" 已报名活动“" + activity.title() +
                                      u8"”，不能重复录入");
        }
    }
    const int enrolled = enrolledCount(activityId);
    if (enrolled >= activity.capacity()) {
        throw ValidationException(u8"活动“" + activity.title() +
                                  u8"”报名人数已达上限（" +
                                  std::to_string(activity.capacity()) +
                                  u8" 人）");
    }
    std::vector<std::string> ids;
    ids.reserve(records_.size());
    for (const auto& r : records_) {
        ids.push_back(r.id());
    }
    const std::string id = nextId("R", ids);
    records_.emplace_back(id, volunteerId, activityId,
                          activity.hoursPerPerson(), activity.date(),
                          cleanNote);
    return id;
}

void VolunteerService::removeRecord(const std::string& id) {
    const std::size_t index = recordIndex(id);
    records_.erase(records_.begin() +
                   static_cast<std::ptrdiff_t>(index));
}

const ServiceRecord& VolunteerService::findRecord(
    const std::string& id) const {
    return records_[recordIndex(id)];
}

int VolunteerService::recordCountForVolunteer(
    const std::string& volunteerId) const {
    int count = 0;
    for (const auto& r : records_) {
        if (r.volunteerId() == volunteerId) {
            ++count;
        }
    }
    return count;
}

int VolunteerService::recordCountForActivity(
    const std::string& activityId) const {
    return enrolledCount(activityId);
}

double VolunteerService::totalHours() const {
    double total = 0.0;
    for (const auto& r : records_) {
        total += r.hours();
    }
    return total;
}

double VolunteerService::hoursOf(const std::string& volunteerId) const {
    double total = 0.0;
    for (const auto& r : records_) {
        if (r.volunteerId() == volunteerId) {
            total += r.hours();
        }
    }
    return total;
}

std::vector<VolunteerStat> VolunteerService::ranking() const {
    std::vector<VolunteerStat> result;
    result.reserve(volunteers_.size());
    for (const auto& v : volunteers_) {
        result.push_back({v, hoursOf(v.id()),
                          recordCountForVolunteer(v.id())});
    }
    std::sort(result.begin(), result.end(),
              [](const VolunteerStat& a, const VolunteerStat& b) {
                  if (a.totalHours != b.totalHours) {
                      return a.totalHours > b.totalHours;
                  }
                  if (a.recordCount != b.recordCount) {
                      return a.recordCount > b.recordCount;
                  }
                  return a.volunteer.studentNo() < b.volunteer.studentNo();
              });
    return result;
}

PopularActivity VolunteerService::mostPopularActivity() const {
    if (activities_.empty() || records_.empty()) {
        return {u8"暂无", 0};
    }
    const Activity* best = nullptr;
    int bestCount = -1;
    for (const auto& a : activities_) {
        const int count = enrolledCount(a.id());
        if (count > bestCount) {
            best = &a;
            bestCount = count;
        }
    }
    if (best == nullptr || bestCount <= 0) {
        return {u8"暂无", 0};
    }
    return {best->title(), bestCount};
}

std::string VolunteerService::describeVolunteer(
    const std::string& id) const {
    const Volunteer& volunteer = findVolunteer(id);
    const Person& person = volunteer; // 向上转型为基类引用
    return person.summary();          // 运行时多态：调用 Volunteer::summary
}

} // namespace vms
