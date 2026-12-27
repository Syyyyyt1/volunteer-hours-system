#include "Person.h"

#include <utility>

namespace vms {

Person::Person(std::string id, std::string name, std::string phone)
    : id_(std::move(id)), name_(std::move(name)), phone_(std::move(phone)) {}

const std::string& Person::id() const noexcept { return id_; }

const std::string& Person::name() const noexcept { return name_; }

const std::string& Person::phone() const noexcept { return phone_; }

std::string Person::summary() const {
    return role() + u8"：" + name_ + u8"（" + id_ + u8"）";
}

} // namespace vms
