#include "Volunteer.h"

#include <utility>

namespace vms {

Volunteer::Volunteer(std::string id, std::string name, std::string phone,
                     std::string studentNo, std::string major)
    : Person(std::move(id), std::move(name), std::move(phone)),
      studentNo_(std::move(studentNo)),
      major_(std::move(major)) {}

const std::string& Volunteer::studentNo() const noexcept { return studentNo_; }

const std::string& Volunteer::major() const noexcept { return major_; }

std::string Volunteer::role() const { return u8"志愿者"; }

std::string Volunteer::summary() const {
    return u8"志愿者：" + name_ + u8"（" + id_ + u8"，学号 " + studentNo_ +
           u8"，专业 " + major_ + u8"）";
}

} // namespace vms
