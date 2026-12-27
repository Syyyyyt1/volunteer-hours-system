#pragma once

#include <stdexcept>
#include <string>

namespace vms {

// 所有业务异常的公共基类，界面层只需捕获 AppException 即可统一提示。
class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message) : std::runtime_error(message) {}
};

// 输入校验失败，例如手机号格式错误、日期不存在、时长为负数等。
class ValidationException : public AppException {
public:
    using AppException::AppException;
};

// 文件打开、读写或数据格式错误。
class FileException : public AppException {
public:
    using AppException::AppException;
};

// 按编号查找记录失败。
class NotFoundException : public AppException {
public:
    using AppException::AppException;
};

// 访问容器中的不存在的下标。
class OutOfRangeException : public AppException {
public:
    using AppException::AppException;
};

} // namespace vms
