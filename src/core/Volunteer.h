#pragma once

#include "Person.h"

namespace vms {

// 志愿者：在 Person 的基础上增加学号与专业信息。
class Volunteer : public Person {
public:
    Volunteer(std::string id, std::string name, std::string phone,
              std::string studentNo, std::string major);

    const std::string& studentNo() const noexcept;
    const std::string& major() const noexcept;

    // 重写基类的虚函数，体现运行时多态。
    std::string role() const override;
    std::string summary() const override;

private:
    std::string studentNo_;
    std::string major_;
};

} // namespace vms
