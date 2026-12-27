#pragma once

#include <string>

namespace vms {

// 服务时长记录：一名志愿者参加一次活动所形成的记录。
class ServiceRecord {
public:
    ServiceRecord(std::string id, std::string volunteerId,
                  std::string activityId, double hours, std::string date,
                  std::string note);

    const std::string& id() const noexcept;
    const std::string& volunteerId() const noexcept;
    const std::string& activityId() const noexcept;
    double hours() const noexcept;
    const std::string& date() const noexcept;
    const std::string& note() const noexcept;

private:
    std::string id_;
    std::string volunteerId_;
    std::string activityId_;
    double hours_;
    std::string date_;
    std::string note_;
};

} // namespace vms
