#pragma once

#include "Activity.h"
#include "ServiceRecord.h"
#include "Volunteer.h"

#include <filesystem>
#include <vector>

namespace vms {

// 数据存储类：负责把三类数据以文本格式写入 data 目录，并能重新读入。
// 文件采用 UTF-8 编码，每行一条记录，字段之间用竖线 | 分隔。
class DataStore {
public:
    explicit DataStore(std::filesystem::path dataDir);

    const std::filesystem::path& dataDir() const noexcept;

    // 如果某个数据文件不存在则视为空数据；读入失败或格式错误抛出 FileException。
    void load(std::vector<Volunteer>& volunteers,
              std::vector<Activity>& activities,
              std::vector<ServiceRecord>& records) const;

    // 写入失败（例如目录无权限、文件被占用）抛出 FileException。
    void save(const std::vector<Volunteer>& volunteers,
              const std::vector<Activity>& activities,
              const std::vector<ServiceRecord>& records) const;

private:
    std::filesystem::path dataDir_;

    void ensureDirectory() const;
};

} // namespace vms
