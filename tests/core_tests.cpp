#include "core/Activity.h"
#include "core/DataStore.h"
#include "core/Exceptions.h"
#include "core/Person.h"
#include "core/ReportWriter.h"
#include "core/ServiceRecord.h"
#include "core/Validator.h"
#include "core/Volunteer.h"
#include "core/VolunteerService.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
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

void testVolunteerService() {
    std::cout << "[test] VolunteerService\n";
    const fs::path dir = freshDir("service");
    VolunteerService service{DataStore(dir / "data")};
    service.load();
    CHECK(service.volunteers().empty());
    CHECK(service.activities().empty());
    CHECK(service.records().empty());
    CHECK(service.ranking().empty());
    CHECK(service.totalHours() == 0.0);
    CHECK_EQ(service.mostPopularActivity().title, std::string(u8"暂无"));
    CHECK_EQ(service.mostPopularActivity().count, 0);

    const std::string v1 =
        service.addVolunteer("2023001", u8"张明", "13800138000",
                             u8"计算机科学与技术");
    const std::string v2 =
        service.addVolunteer("2023002", u8"李华", "13900139000",
                             u8"软件工程");
    const std::string v3 =
        service.addVolunteer("2023003", u8"王芳", "13700137000",
                             u8"汉语言文学");
    CHECK_EQ(v1, std::string("V001"));
    CHECK_EQ(v2, std::string("V002"));
    CHECK_EQ(v3, std::string("V003"));
    CHECK_EQ(service.describeVolunteer(v1),
             std::string(u8"志愿者：张明（V001，学号 2023001，专业 "
                         u8"计算机科学与技术）"));
    CHECK_THROWS(service.addVolunteer("2023001", u8"重复学号",
                                      "13800138000", u8"数学"),
                 ValidationException);
    CHECK_THROWS(service.addVolunteer("12", u8"王五", "13800138000",
                                      u8"数学"),
                 ValidationException);
    CHECK_THROWS(service.addVolunteer("2023004", u8"王五", "123",
                                      u8"数学"),
                 ValidationException);
    CHECK_EQ(service.volunteers().size(), static_cast<std::size_t>(3));
    CHECK_THROWS(service.updateVolunteer(v2, "2023001", u8"李华",
                                         "13900139000", u8"软件工程"),
                 ValidationException);
    service.updateVolunteer(v2, "2023002", u8"李华", "13900139000",
                            u8"软件工程（卓越班）");
    CHECK_EQ(service.findVolunteer(v2).major(),
             std::string(u8"软件工程（卓越班）"));
    CHECK_THROWS(service.updateVolunteer("V999", "2023999", u8"不存在",
                                         "13900139000", u8"软件工程"),
                 NotFoundException);

    const std::string a1 = service.addActivity(
        u8"校园清扫", u8"校内", "2026-11-10", u8"图书馆广场", "2", "20");
    const std::string a2 = service.addActivity(
        u8"社区助老", u8"校外", "2026-11-15", u8"幸福社区", "3.5", "2");
    CHECK_EQ(a1, std::string("A001"));
    CHECK_EQ(a2, std::string("A002"));
    CHECK(service.findActivity(a1).hoursPerPerson() == 2.0);
    CHECK_EQ(service.findActivity(a2).capacity(), 2);
    CHECK(service.findActivity(a2).place() == u8"幸福社区");
    CHECK_THROWS(service.addActivity(u8"错误活动", u8"其他", "2026-11-20",
                                     u8"某地", "2", "10"),
                 ValidationException);
    CHECK_THROWS(service.addActivity(u8"错误活动", u8"校内", "2026-02-30",
                                     u8"某地", "2", "10"),
                 ValidationException);
    CHECK_THROWS(service.addActivity(u8"错误活动", u8"校内", "2026-11-20",
                                     u8"某地", "0.3", "10"),
                 ValidationException);
    CHECK_THROWS(service.updateActivity("A999", u8"不存在", u8"校内",
                                        "2026-11-20", u8"某地", "2", "10"),
                 NotFoundException);

    const std::string r1 = service.addRecord(v1, a1, u8"表现积极");
    const std::string r2 = service.addRecord(v2, a1, "");
    const std::string r3 = service.addRecord(v1, a2, u8"社区助老");
    const std::string r4 = service.addRecord(v2, a2, "");
    CHECK_EQ(r1, std::string("R001"));
    CHECK_EQ(r4, std::string("R004"));
    CHECK(service.findRecord(r1).hours() == 2.0);
    CHECK_EQ(service.findRecord(r1).date(), std::string("2026-11-10"));
    CHECK_EQ(service.findRecord(r1).note(), std::string(u8"表现积极"));
    CHECK_THROWS(service.addRecord(v1, a1, u8"重复"), ValidationException);
    CHECK_THROWS(service.addRecord(v3, a2, u8"超额"), ValidationException);
    CHECK_THROWS(service.addRecord("V999", a1, ""), NotFoundException);
    CHECK_THROWS(service.addRecord(v1, "A999", ""), NotFoundException);
    CHECK_EQ(service.enrolledCount(a2), 2);
    CHECK_EQ(service.recordCountForVolunteer(v1), 2);
    CHECK_EQ(service.recordCountForActivity(a1), 2);
    CHECK(service.hoursOf(v1) == 5.5);
    CHECK(service.hoursOf(v2) == 5.5);
    CHECK(service.hoursOf(v3) == 0.0);
    CHECK(service.totalHours() == 11.0);

    const auto ranking = service.ranking();
    CHECK_EQ(ranking.size(), static_cast<std::size_t>(3));
    CHECK_EQ(ranking[0].volunteer.id(), std::string("V001"));
    CHECK_EQ(ranking[1].volunteer.id(), std::string("V002"));
    CHECK_EQ(ranking[2].volunteer.id(), std::string("V003"));
    CHECK(ranking[0].totalHours == 5.5);
    CHECK_EQ(ranking[0].recordCount, 2);
    CHECK(ranking[2].totalHours == 0.0);
    CHECK_EQ(ranking[2].recordCount, 0);
    const PopularActivity popular = service.mostPopularActivity();
    CHECK_EQ(popular.title, std::string(u8"校园清扫"));
    CHECK_EQ(popular.count, 2);

    // 修改活动时长和日期后，已有记录同步更新；容量不能低于已报名人数。
    service.updateActivity(a2, u8"社区助老", u8"校外", "2026-11-16",
                           u8"幸福社区", "4", "3");
    CHECK(service.findActivity(a2).hoursPerPerson() == 4.0);
    CHECK(service.findRecord(r3).hours() == 4.0);
    CHECK_EQ(service.findRecord(r4).date(), std::string("2026-11-16"));
    CHECK(service.hoursOf(v1) == 6.0);
    CHECK(service.totalHours() == 12.0);
    CHECK_THROWS(service.updateActivity(a2, u8"社区助老", u8"校外",
                                        "2026-11-16", u8"幸福社区", "4", "1"),
                 ValidationException);
    CHECK(service.findActivity(a2).capacity() == 3);
    CHECK_EQ(service.findActivity(a2).date(), std::string("2026-11-16"));

    // 越界访问与按编号查找失败。
    CHECK_THROWS(service.volunteerAt(100), OutOfRangeException);
    CHECK_THROWS(service.activityAt(100), OutOfRangeException);
    CHECK_THROWS(service.recordAt(100), OutOfRangeException);
    CHECK_THROWS(service.findVolunteer("V999"), NotFoundException);
    CHECK_THROWS(service.findActivity("A999"), NotFoundException);
    CHECK_THROWS(service.findRecord("R999"), NotFoundException);

    // 保存后由新的服务对象重新加载，验证持久化。
    service.save();
    CHECK(fs::exists(service.dataDir() / "volunteers.txt"));
    CHECK(fs::exists(service.dataDir() / "activities.txt"));
    CHECK(fs::exists(service.dataDir() / "records.txt"));

    VolunteerService restored{DataStore(dir / "data")};
    restored.load();
    CHECK_EQ(restored.volunteers().size(), static_cast<std::size_t>(3));
    CHECK_EQ(restored.activities().size(), static_cast<std::size_t>(2));
    CHECK_EQ(restored.records().size(), static_cast<std::size_t>(4));
    CHECK_EQ(restored.describeVolunteer(v1),
             std::string(u8"志愿者：张明（V001，学号 2023001，专业 "
                         u8"计算机科学与技术）"));
    CHECK_EQ(restored.findVolunteer(v2).major(),
             std::string(u8"软件工程（卓越班）"));
    CHECK(restored.hoursOf(v1) == 6.0);
    CHECK(restored.totalHours() == 12.0);
    CHECK_EQ(restored.findRecord(r3).date(), std::string("2026-11-16"));
    CHECK_EQ(restored.findRecord(r3).note(), std::string(u8"社区助老"));
    CHECK_EQ(restored.findActivity(a2).capacity(), 3);

    // 级联删除：删除志愿者会删除其记录，删除活动会删除相关记录。
    restored.removeVolunteer(v2);
    CHECK_EQ(restored.volunteers().size(), static_cast<std::size_t>(2));
    CHECK_EQ(restored.records().size(), static_cast<std::size_t>(2));
    CHECK_THROWS(restored.findVolunteer(v2), NotFoundException);
    restored.removeActivity(a1);
    CHECK_EQ(restored.activities().size(), static_cast<std::size_t>(1));
    CHECK_EQ(restored.records().size(), static_cast<std::size_t>(1));
    CHECK_EQ(restored.records()[0].id(), std::string("R003"));
    restored.removeRecord(r3);
    CHECK(restored.records().empty());
    CHECK(restored.totalHours() == 0.0);
    CHECK_THROWS(restored.removeRecord(r3), NotFoundException);
    restored.save();
    restored.load();
    CHECK_EQ(restored.volunteers().size(), static_cast<std::size_t>(2));
    CHECK_EQ(restored.activities().size(), static_cast<std::size_t>(1));
    CHECK(restored.records().empty());

    // 加载时校验引用完整性与学号唯一性，失败不破坏原有内存数据。
    const fs::path badRefDir = freshDir("service_bad_ref");
    {
        std::ofstream vout(badRefDir / "volunteers.txt", std::ios::binary);
        vout << "V001|Test|13800138000|2023001|CS\n";
        std::ofstream aout(badRefDir / "activities.txt", std::ios::binary);
        aout << "A001|Clean|校内|2026-11-10|Square|2.0|5\n";
        std::ofstream rout(badRefDir / "records.txt", std::ios::binary);
        rout << "R001|V999|A001|2.0|2026-11-10|\n";
    }
    VolunteerService badRef{DataStore(badRefDir)};
    CHECK_THROWS(badRef.load(), FileException);
    CHECK(badRef.volunteers().empty());

    const fs::path dupStudentDir = freshDir("service_dup_student");
    {
        std::ofstream vout(dupStudentDir / "volunteers.txt", std::ios::binary);
        vout << "V001|TestA|13800138000|2023001|CS\n";
        vout << "V002|TestB|13900139000|2023001|EE\n";
    }
    VolunteerService dupStudent{DataStore(dupStudentDir)};
    CHECK_THROWS(dupStudent.load(), FileException);
    CHECK(dupStudent.volunteers().empty());
}

void testReportWriter() {
    std::cout << "[test] ReportWriter\n";
    const fs::path dir = freshDir("report");
    VolunteerService service{DataStore(dir / "data")};
    service.load();
    const std::string v1 =
        service.addVolunteer("2023001", u8"张明", "13800138000",
                             u8"计算机科学与技术");
    const std::string v2 =
        service.addVolunteer("2023002", u8"李华", "13900139000",
                             u8"软件工程");
    const std::string a1 = service.addActivity(
        u8"校园清扫", u8"校内", "2026-11-10", u8"图书馆广场", "2", "20");
    service.addRecord(v1, a1, u8"表现积极");
    service.addRecord(v2, a1, "");
    service.save();

    ReportWriter writer(service);
    const std::string csv = writer.buildCsv();
    const std::string bom("\xEF\xBB\xBF");
    CHECK(csv.size() > 3);
    CHECK(csv.compare(0, 3, bom) == 0);
    CHECK(csv.find(u8"志愿者时长排行榜") != std::string::npos);
    CHECK(csv.find(u8"张明") != std::string::npos);
    CHECK(csv.find(u8"李华") != std::string::npos);
    CHECK(csv.find(u8"累计志愿时长（小时）,4.0") != std::string::npos);
    CHECK(csv.find(u8"最受欢迎活动,校园清扫") != std::string::npos);
    CHECK(csv.find(u8"剩余名额") != std::string::npos);

    const fs::path outFile = dir / u8"导出" / "report.csv";
    writer.exportCsv(outFile);
    CHECK(fs::exists(outFile));
    CHECK(fs::file_size(outFile) > 100);
    std::ifstream in(outFile, std::ios::binary);
    const std::string content((std::istreambuf_iterator<char>(in)),
                              std::istreambuf_iterator<char>());
    CHECK(content.compare(0, 3, bom) == 0);
    CHECK(content.find(u8"志愿者总数,2") != std::string::npos);
    CHECK(content.find(u8"活动总数,1") != std::string::npos);
    CHECK(content.find(u8"服务记录总数,2") != std::string::npos);
    CHECK_THROWS(writer.exportCsv(dir), FileException);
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
        testVolunteerService();
        testReportWriter();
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
