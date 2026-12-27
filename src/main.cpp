#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <commctrl.h>

#include "core/DataStore.h"
#include "core/Exceptions.h"
#include "core/VolunteerService.h"
#include "ui/MainWindow.h"
#include "ui/TextConv.h"

#include <filesystem>
#include <string>

namespace {

// 数据目录查找规则：
// 1. 从可执行文件所在目录向上最多查找 3 层，若发现工程标记文件（.vcxproj、.git 或 README.md），
//    则使用该工程根目录下的 data 文件夹；
// 2. 否则把 data 文件夹放在可执行文件旁边。
// 这样无论从 bin 目录运行程序，还是把 exe 拷贝到别处，都能找到（或创建）数据目录。
std::filesystem::path findDataDirectory() {
    wchar_t buffer[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    const std::filesystem::path exeDir =
        length > 0 ? std::filesystem::path(buffer).parent_path()
                   : std::filesystem::current_path();
    std::filesystem::path dir = exeDir;
    for (int depth = 0; depth < 4; ++depth) {
        std::error_code ec;
        if (std::filesystem::exists(dir / "VolunteerSystem.vcxproj", ec) ||
            std::filesystem::exists(dir / ".git", ec) ||
            std::filesystem::exists(dir / "README.md", ec)) {
            return dir / "data";
        }
        const std::filesystem::path parent = dir.parent_path();
        if (parent.empty() || parent == dir) {
            break;
        }
        dir = parent;
    }
    return exeDir / "data";
}

} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    SetProcessDPIAware();

    INITCOMMONCONTROLSEX controls{};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES |
                     ICC_TAB_CLASSES | ICC_BAR_CLASSES |
                     ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&controls);

    try {
        vms::VolunteerService service{vms::DataStore(findDataDirectory())};
        std::wstring startupWarning;
        try {
            service.load();
        } catch (const vms::AppException& error) {
            startupWarning =
                L"数据加载失败，程序将以空数据启动：\n" +
                vms::utf8ToWide(error.what());
        } catch (const std::exception& error) {
            startupWarning =
                L"数据加载失败，程序将以空数据启动：\n" +
                vms::utf8ToWide(error.what());
        }

        vms::MainWindow window(service);
        return window.run(instance, showCommand, startupWarning);
    } catch (const std::exception& error) {
        const std::wstring text =
            L"程序启动失败：\n" + vms::utf8ToWide(error.what());
        MessageBoxW(nullptr, text.c_str(), L"志愿时长管理系统",
                    MB_OK | MB_ICONERROR);
        return 1;
    }
}
