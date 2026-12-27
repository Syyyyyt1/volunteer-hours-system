#pragma once

#include <string>

namespace vms {

// 人员抽象基类：封装所有人员共有的编号、姓名和联系电话。
// role() 与 summary() 为虚函数，由派生类给出各自的行为。
class Person {
public:
    Person(std::string id, std::string name, std::string phone);
    virtual ~Person() = default;

    const std::string& id() const noexcept;
    const std::string& name() const noexcept;
    const std::string& phone() const noexcept;

    // 纯虚函数：Person 不能直接实例化。
    virtual std::string role() const = 0;
    virtual std::string summary() const;

protected:
    std::string id_;
    std::string name_;
    std::string phone_;
};

} // namespace vms
