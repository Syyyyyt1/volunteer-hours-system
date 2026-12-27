#pragma once

#include "Activity.h"
#include "DataStore.h"
#include "ServiceRecord.h"
#include "Volunteer.h"

#include <cstddef>
#include <string>
#include <vector>

namespace vms {

// 志愿者时长统计结果（排行榜中的一行）。
struct VolunteerStat {
    Volunteer volunteer;
    double totalHours;
    int recordCount;
};

// 活动报名情况的简要结果。
struct PopularActivity {
    std::string title;
    int count;
};

// 业务服务层：集中实现增删改查、唯一性校验、容量控制、级联删除与统计。
// 界面层只与本类交互，不直接操作文件。
class VolunteerService {
public:
    explicit VolunteerService(DataStore store);

    // 从数据文件加载全部数据；读入失败或数据不一致时抛出 FileException，
    // 且保持原有内存数据不变。
    void load();
    // 把当前内存数据写入数据文件，失败抛出 FileException。
    void save() const;
    const std::filesystem::path& dataDir() const noexcept;

    const std::vector<Volunteer>& volunteers() const noexcept;
    const std::vector<Activity>& activities() const noexcept;
    const std::vector<ServiceRecord>& records() const noexcept;

    // 带越界检查的下标访问，下标非法时抛出 OutOfRangeException。
    const Volunteer& volunteerAt(std::size_t index) const;
    const Activity& activityAt(std::size_t index) const;
    const ServiceRecord& recordAt(std::size_t index) const;

    // ---------- 志愿者 ----------
    // 参数顺序：学号、姓名、手机号、专业。返回自动生成的新编号。
    std::string addVolunteer(const std::string& studentNo,
                             const std::string& name,
                             const std::string& phone,
                             const std::string& major);
    void updateVolunteer(const std::string& id,
                         const std::string& studentNo,
                         const std::string& name,
                         const std::string& phone,
                         const std::string& major);
    // 删除志愿者时同时删除其全部时长记录。
    void removeVolunteer(const std::string& id);
    const Volunteer& findVolunteer(const std::string& id) const;

    // ---------- 活动 ----------
    // 时长与人数上限以字符串传入，由服务层统一校验。
    std::string addActivity(const std::string& title,
                            const std::string& category,
                            const std::string& date,
                            const std::string& place,
                            const std::string& hoursPerPerson,
                            const std::string& capacity);
    void updateActivity(const std::string& id,
                        const std::string& title,
                        const std::string& category,
                        const std::string& date,
                        const std::string& place,
                        const std::string& hoursPerPerson,
                        const std::string& capacity);
    // 删除活动时同时删除与该活动关联的全部时长记录。
    void removeActivity(const std::string& id);
    const Activity& findActivity(const std::string& id) const;
    int enrolledCount(const std::string& activityId) const;

    // ---------- 时长记录 ----------
    // 时长和日期自动取自活动；同一志愿者不能重复报名同一活动。
    std::string addRecord(const std::string& volunteerId,
                          const std::string& activityId,
                          const std::string& note);
    void removeRecord(const std::string& id);
    const ServiceRecord& findRecord(const std::string& id) const;

    int recordCountForVolunteer(const std::string& volunteerId) const;
    int recordCountForActivity(const std::string& activityId) const;

    // ---------- 统计 ----------
    double totalHours() const;
    double hoursOf(const std::string& volunteerId) const;
    // 按累计时长从高到低排序；时长相同按记录数、学号排序。
    std::vector<VolunteerStat> ranking() const;
    PopularActivity mostPopularActivity() const;

    // 通过 Person 基类引用调用虚函数 summary()，体现运行时多态。
    std::string describeVolunteer(const std::string& id) const;

private:
    DataStore store_;
    std::vector<Volunteer> volunteers_;
    std::vector<Activity> activities_;
    std::vector<ServiceRecord> records_;

    std::size_t volunteerIndex(const std::string& id) const;
    std::size_t activityIndex(const std::string& id) const;
    std::size_t recordIndex(const std::string& id) const;
    static std::string nextId(const std::string& prefix,
                              const std::vector<std::string>& existing);
};

} // namespace vms
