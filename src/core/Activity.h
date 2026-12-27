#pragma once

#include <string>

namespace vms {

// 志愿活动：记录活动基本信息、单人可获得的时长以及人数上限。
class Activity {
public:
    Activity(std::string id, std::string title, std::string category,
             std::string date, std::string place, double hoursPerPerson,
             int capacity);

    const std::string& id() const noexcept;
    const std::string& title() const noexcept;
    const std::string& category() const noexcept;
    const std::string& date() const noexcept;
    const std::string& place() const noexcept;
    double hoursPerPerson() const noexcept;
    int capacity() const noexcept;

private:
    std::string id_;
    std::string title_;
    std::string category_;
    std::string date_;
    std::string place_;
    double hoursPerPerson_;
    int capacity_;
};

} // namespace vms
