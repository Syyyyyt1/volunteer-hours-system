#include "core/Activity.h"
#include "core/DataStore.h"
#include "core/Exceptions.h"
#include "core/Person.h"
#include "core/ServiceRecord.h"
#include "core/Validator.h"
#include "core/Volunteer.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;
using namespace vms;

namespace {

int g_total = 0;
int g_failed = 0;

void report(bool ok, const std::string& what, int line) {
    ++g_total;
    if (!ok) {
        ++g_failed;
        std::cerr << "[FAIL] line " << line << ": " << what << '\n';
    }
}

#define CHECK(condition) \
    report(static_cast<bool>(condition), #condition, __LINE__)

#define CHECK_EQ(actual, expected)                                         \
    do {                                                                   \
        const auto& a_ = (actual);                                         \
        const auto& e_ = (expected);                                       \
        bool ok_ = (a_ == e_);                                             \
        if (!ok_) {                                                        \
            std::cerr << "       actual = " << a_ << ", expected = " << e_ \
                      << '\n';                                             \
        }                                                                  \
        report(ok_, #actual " == " #expected, __LINE__);                   \
    } while (false)

#define CHECK_THROWS(expression, exceptionType)                           \
    do {                                                                  \
        bool caught_ = false;                                             \
        try {                                                             \
            expression;                                                   \
        } catch (const exceptionType&) {                                  \
            caught_ = true;                                               \
        } catch (...) {                                                   \
        }                                                                 \
        report(caught_, #expression " throws " #exceptionType, __LINE__); \
    } while (false)

const std::string kBaseDir = "test_temp_data";

fs::path freshDir(const std::string& name) {
    const fs::path dir = fs::path(kBaseDir) / name;
    fs::remove_all(dir);
    fs::create_directories(dir);
    return dir;
}

void testPersonPolymorphism() {
    std::cout << "[test] Person polymorphism\n";
    Volunteer volunteer("V001", u8"张明", "13800138000", "2023001",
                        u8"计算机科学与技术");
    Person* person = &volunteer; // 向上转型
    CHECK_EQ(person->role(), std::string(u8"志愿者"));
    CHECK(person->summary().find(u8"学号 2023001") != std::string::npos);
    CHECK(person->summary().find(u8"张明") != std::string::npos);
    CHECK_EQ(person->id(), std::string("V001"));
    CHECK_THROWS((void)Volunteer("V002", u8"", "13800138000", "2023002",
                                 u8"软件工程")
                         .name()
                         .at(0),
                 std::out_of_range);
}

void testValidator() {
    std::cout << "[test] Validator\n";
    CHECK_EQ(Validator::trim("  abc \t\r\n"), std::string("abc"));
    CHECK_EQ(Validator::utf8Length(u8"志愿者ABC"), static_cast<std::size_t>(6));

    CHECK_EQ(Validator::requireText(u8"  张明  ", u8"姓名", 20),
             std::string(u8"张明"));
    CHECK_THROWS(Validator::requireText("   ", u8"姓名", 20),
                 ValidationException);
    CHECK_THROWS(Validator::requireText("a|b", u8"姓名", 20),
                 ValidationException);
    CHECK_THROWS(Validator::requireText("123456789012345678901", u8"姓名", 20),
                 ValidationException);

    CHECK_EQ(Validator::studentNo(" 2023a01 "), std::string("2023A01"));
    CHECK_THROWS(Validator::studentNo("12"), ValidationException);
    CHECK_THROWS(Validator::studentNo("2023-01"), ValidationException);

    CHECK_EQ(Validator::phone("13800138000"), std::string("13800138000"));
    CHECK_THROWS(Validator::phone("1380013800"), ValidationException);
    CHECK_THROWS(Validator::phone("23800138000"), ValidationException);
    CHECK_THROWS(Validator::phone("1380013800a"), ValidationException);

    CHECK_EQ(Validator::date("2024-02-29"), std::string("2024-02-29"));
    CHECK_THROWS(Validator::date("2023-02-29"), ValidationException);
    CHECK_THROWS(Validator::date("2026-13-01"), ValidationException);
    CHECK_THROWS(Validator::date("2026/01/01"), ValidationException);

    CHECK_EQ(Validator::category(u8"校内"), std::string(u8"校内"));
    CHECK_THROWS(Validator::category(u8"其他"), ValidationException);

    CHECK(Validator::hours("2") == 2.0);
    CHECK(Validator::hours(" 2.5 ") == 2.5);
    CHECK_THROWS(Validator::hours("0.3"), ValidationException);
    CHECK_THROWS(Validator::hours("25"), ValidationException);
    CHECK_THROWS(Validator::hours("abc"), ValidationException);
    CHECK_THROWS(Validator::hours("2abc"), ValidationException);

    CHECK_EQ(Validator::capacity("30"), 30);
    CHECK_THROWS(Validator::capacity("0"), ValidationException);
    CHECK_THROWS(Validator::capacity("501"), ValidationException);
    CHECK_THROWS(Validator::capacity("3.5"), ValidationException);
    CHECK_THROWS(Validator::capacity("abc"), ValidationException);

    CHECK_EQ(Validator::optionalText("   ", u8"备注", 80), std::string());
    CHECK_EQ(Validator::optionalText(u8" 表现积极 ", u8"备注", 80),
             std::string(u8"表现积极"));
}

void testDataStore() {
    std::cout << "[test] DataStore\n";
    const fs::path dir = freshDir("datastore");
    const fs::path dataDir = dir / u8"数据";
    DataStore store(dataDir);

    std::vector<Volunteer> volunteers;
    std::vector<Activity> activities;
    std::vector<ServiceRecord> records;
    store.load(volunteers, activities, records);
    CHECK(volunteers.empty() && activities.empty() && records.empty());
    CHECK(fs::is_directory(dataDir));

    volunteers.emplace_back("V001", u8"张明", "13800138000", "2023001",
                            u8"计算机科学与技术");
    volunteers.emplace_back("V002", u8"李华", "13900139000", "2023002",
                            u8"软件工程");
    activities.emplace_back("A001", u8"校园清扫", u8"校内", "2026-11-10",
                            u8"图书馆广场", 2.0, 20);
    records.emplace_back("R001", "V001", "A001", 2.0, "2026-11-10",
                         u8"表现积极");
    records.emplace_back("R002", "V002", "A001", 2.0, "2026-11-10", "");
    store.save(volunteers, activities, records);

    CHECK(fs::exists(dataDir / "volunteers.txt"));
    CHECK(fs::exists(dataDir / "activities.txt"));
    CHECK(fs::exists(dataDir / "records.txt"));

    std::vector<Volunteer> loadedVolunteers;
    std::vector<Activity> loadedActivities;
    std::vector<ServiceRecord> loadedRecords;
    DataStore freshStore(dataDir);
    freshStore.load(loadedVolunteers, loadedActivities, loadedRecords);
    CHECK_EQ(loadedVolunteers.size(), static_cast<std::size_t>(2));
    CHECK_EQ(loadedActivities.size(), static_cast<std::size_t>(1));
    CHECK_EQ(loadedRecords.size(), static_cast<std::size_t>(2));
    CHECK_EQ(loadedVolunteers[0].name(), std::string(u8"张明"));
    CHECK_EQ(loadedVolunteers[1].major(), std::string(u8"软件工程"));
    CHECK_EQ(loadedActivities[0].title(), std::string(u8"校园清扫"));
    CHECK(loadedActivities[0].hoursPerPerson() == 2.0);
    CHECK_EQ(loadedActivities[0].capacity(), 20);
    CHECK_EQ(loadedRecords[0].note(), std::string(u8"表现积极"));
    CHECK_EQ(loadedRecords[1].note(), std::string(""));
    CHECK(loadedRecords[0].hours() == 2.0);

    // 缺少末尾空字段、字段数不足都应作为格式错误处理。
    const fs::path badDir = freshDir("datastore_bad");
    {
        std::ofstream out(badDir / "volunteers.txt", std::ios::binary);
        out << "V001|only-two-fields\n";
    }
    std::vector<Volunteer> badVolunteers;
    std::vector<Activity> badActivities;
    std::vector<ServiceRecord> badRecords;
    DataStore badStore(badDir);
    CHECK_THROWS(
        badStore.load(badVolunteers, badActivities, badRecords),
        FileException);
    CHECK(badVolunteers.empty());

    // 非法手机号同样应抛出 FileException。
    const fs::path badPhoneDir = freshDir("datastore_bad_phone");
    {
        std::ofstream out(badPhoneDir / "volunteers.txt", std::ios::binary);
        out << "V001|" << u8"张明" << "|123|2023001|" << u8"计算机"
            << "\n";
    }
    CHECK_THROWS(badStore.load(badVolunteers, badActivities, badRecords),
                 FileException);
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try {
        fs::remove_all(kBaseDir);
        testPersonPolymorphism();
        testValidator();
        testDataStore();
        fs::remove_all(kBaseDir);
    } catch (const std::exception& e) {
        std::cerr << "[FATAL] unexpected exception: " << e.what() << '\n';
        return 2;
    }
    std::cout << "\n" << (g_total - g_failed) << "/" << g_total
              << " checks passed.\n";
    if (g_failed == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }
    std::cout << g_failed << " checks failed.\n";
    return 1;
}
