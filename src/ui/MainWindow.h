#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <commctrl.h>

#include "core/Exceptions.h"
#include "core/VolunteerService.h"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace vms {

// 主窗口类：负责创建 Win32 控件、响应菜单/按钮/列表消息，
// 并在界面文本与核心层的 UTF-8 字符串之间做转换。
class MainWindow {
public:
    explicit MainWindow(VolunteerService& service);
    ~MainWindow();

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    // 创建窗口并进入消息循环；startupWarning 非空时在窗口显示后提示。
    int run(HINSTANCE instance, int showCommand,
            const std::wstring& startupWarning);

private:
    VolunteerService& service_;
    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    int dpi_ = 96;

    HICON iconBig_ = nullptr;
    HICON iconSmall_ = nullptr;
    HBRUSH backgroundBrush_ = nullptr;
    HFONT fontUi_ = nullptr;
    HFONT fontBold_ = nullptr;
    HFONT fontBody_ = nullptr;
    HFONT fontSummary_ = nullptr;
    HFONT fontTitle_ = nullptr;
    HFONT fontSubtitle_ = nullptr;
    HMENU menu_ = nullptr;
    HACCEL accelerator_ = nullptr;

    HWND tab_ = nullptr;
    HWND lvVolunteer_ = nullptr;
    HWND lvActivity_ = nullptr;
    HWND lvRecord_ = nullptr;
    HWND lvRank_ = nullptr;

    HWND edStudentNo_ = nullptr;
    HWND edName_ = nullptr;
    HWND edPhone_ = nullptr;
    HWND edMajor_ = nullptr;

    HWND edActTitle_ = nullptr;
    HWND cbActCategory_ = nullptr;
    HWND edActDate_ = nullptr;
    HWND edActPlace_ = nullptr;
    HWND edActHours_ = nullptr;
    HWND edActCapacity_ = nullptr;

    HWND cbRecVolunteer_ = nullptr;
    HWND cbRecActivity_ = nullptr;
    HWND edRecNote_ = nullptr;

    HWND lblOverview_ = nullptr;
    HWND hintLabel_ = nullptr;
    HWND statusLabel_ = nullptr;

    // 0~3 对应四个标签页的控件，4 存放始终可见的底部提示/状态标签。
    std::vector<HWND> tabControls_[5];
    int currentTab_ = 0;
    bool updatingUi_ = false;

    std::string selectedVolunteerId_;
    std::string selectedActivityId_;
    std::string selectedRecordId_;

    COLORREF statusColor_ = RGB(55, 65, 81);
    std::wstring headerLine1_;
    std::wstring headerLine2_;

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message,
                                       WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(HWND hwnd, UINT message, WPARAM wParam,
                          LPARAM lParam);

    int px(int value) const;
    bool createFonts();
    void createMenu();
    bool createControls();

    HWND addTabControl(int tab, HWND control);
    HWND addList(int tab, int id, int x, int y, int width, int height);
    HWND addLabel(int tab, int id, const std::wstring& text, int x, int y,
                  int width, int height, DWORD style,
                  HFONT font = nullptr);
    HWND addEdit(int tab, int id, int x, int y, int width, int height,
                 DWORD style = 0);
    HWND addButton(int tab, int id, const std::wstring& text, int x, int y,
                   int width, int height);
    HWND addCombo(int tab, int id, int x, int y, int width, int height);
    HWND addGroup(int tab, const std::wstring& text, int x, int y,
                  int width, int height);
    void addColumn(HWND list, const wchar_t* title, int width,
                   int format = LVCFMT_LEFT);

    // 统一捕获业务异常、越界异常与其它标准异常，避免界面线程崩溃。
    template <typename Function>
    void guarded(Function&& action) {
        try {
            action();
        } catch (const AppException& error) {
            showError(error.what());
        } catch (const std::out_of_range& error) {
            showError(std::string(u8"访问越界：") + error.what());
        } catch (const std::exception& error) {
            showError(std::string(u8"发生未知错误：") + error.what());
        }
    }

    void showError(const std::string& message);
    void showInfo(const std::wstring& message);
    void setStatus(const std::string& message, bool success = true);

    void refreshAll();
    void refreshHeader();
    void refreshVolunteers();
    void refreshActivities();
    void refreshRecords();
    void refreshCombos();
    void refreshStatistics();
    void updateHint();
    void showTab(int tab);

    void insertRow(HWND list, int row, long index,
                   const std::vector<std::wstring>& columns);
    void fillVolunteerForm(std::size_t index);
    void fillActivityForm(std::size_t index);
    void clearVolunteerForm();
    void clearActivityForm();
    void clearRecordForm();

    void onAddVolunteer();
    void onUpdateVolunteer();
    void onDeleteVolunteer();
    void onAddActivity();
    void onUpdateActivity();
    void onDeleteActivity();
    void onAddRecord();
    void onDeleteRecord();
    void onTabChanged();
    void onVolunteerSelected(int row);
    void onActivitySelected(int row);
    void onRecordSelected(int row);
    void showAbout();
    void showHelp();
    void onExportReport();

    std::string textOf(HWND edit) const;
    void setEditText(HWND edit, const std::string& text) const;
    int comboIndex(HWND combo) const;
};

} // namespace vms
