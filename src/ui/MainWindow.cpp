#include "MainWindow.h"

#include "TextConv.h"
#include "core/Exceptions.h"
#include "core/Format.h"
#include "core/ReportWriter.h"

#include <commdlg.h>
#include <uxtheme.h>
#include <windowsx.h>

#include <cwchar>
#include <filesystem>
#include <utility>

namespace vms {

namespace {

constexpr wchar_t kWindowClass[] = L"VolunteerSystemMainWindow";
constexpr int kHeaderHeight = 96;
constexpr wchar_t kWindowTitle[] = L"志愿时长管理系统";

enum ControlId : int {
    IDC_TAB = 100,
    IDC_LV_VOLUNTEER = 101,
    IDC_LV_ACTIVITY = 102,
    IDC_LV_RECORD = 103,
    IDC_LV_RANK = 104,

    IDC_ED_STUDENTNO = 200,
    IDC_ED_NAME = 201,
    IDC_ED_PHONE = 202,
    IDC_ED_MAJOR = 203,
    IDC_BTN_V_ADD = 210,
    IDC_BTN_V_UPDATE = 211,
    IDC_BTN_V_DELETE = 212,
    IDC_BTN_V_CLEAR = 213,

    IDC_ED_ACT_TITLE = 300,
    IDC_CB_ACT_CATEGORY = 301,
    IDC_ED_ACT_DATE = 302,
    IDC_ED_ACT_PLACE = 303,
    IDC_ED_ACT_HOURS = 304,
    IDC_ED_ACT_CAPACITY = 305,
    IDC_BTN_A_ADD = 310,
    IDC_BTN_A_UPDATE = 311,
    IDC_BTN_A_DELETE = 312,
    IDC_BTN_A_CLEAR = 313,

    IDC_CB_REC_VOLUNTEER = 400,
    IDC_CB_REC_ACTIVITY = 401,
    IDC_ED_REC_NOTE = 402,
    IDC_BTN_R_ADD = 410,
    IDC_BTN_R_DELETE = 411,
    IDC_BTN_R_CLEAR = 412,

    IDC_STATIC_OVERVIEW = 500,
    IDC_BTN_STAT_REFRESH = 501,
    IDC_BTN_STAT_EXPORT = 502,

    IDC_LBL_HINT = 600,
    IDC_LBL_STATUS = 601,

    IDM_EXIT = 700,
    IDM_ABOUT = 701,
    IDM_SAVE = 702,
    IDM_RELOAD = 703,
    IDM_EXPORT = 704,
    IDM_HELP = 705
};

HMENU controlId(int id) {
    return reinterpret_cast<HMENU>(static_cast<INT_PTR>(id));
}

std::wstring hoursText(double hours) {
    return utf8ToWide(formatHours(hours));
}

} // namespace

MainWindow::MainWindow(VolunteerService& service) : service_(service) {}

MainWindow::~MainWindow() {
    if (fontUi_) {
        DeleteObject(fontUi_);
    }
    if (fontBold_) {
        DeleteObject(fontBold_);
    }
    if (fontBody_) {
        DeleteObject(fontBody_);
    }
    if (fontSummary_) {
        DeleteObject(fontSummary_);
    }
    if (fontTitle_) {
        DeleteObject(fontTitle_);
    }
    if (fontSubtitle_) {
        DeleteObject(fontSubtitle_);
    }
    if (backgroundBrush_) {
        DeleteObject(backgroundBrush_);
    }
    if (menu_) {
        DestroyMenu(menu_);
    }
    if (accelerator_) {
        DestroyAcceleratorTable(accelerator_);
    }
}

int MainWindow::px(int value) const {
    return MulDiv(value, dpi_, 96);
}

int MainWindow::run(HINSTANCE instance, int showCommand,
                    const std::wstring& startupWarning) {
    instance_ = instance;

    HDC screenDc = GetDC(nullptr);
    if (screenDc != nullptr) {
        dpi_ = GetDeviceCaps(screenDc, LOGPIXELSX);
        ReleaseDC(nullptr, screenDc);
    }
    if (dpi_ <= 0) {
        dpi_ = 96;
    }

    // 与系统分组框内部背景保持一致，避免标签出现色块。
    backgroundBrush_ = CreateSolidBrush(RGB(249, 249, 249));
    iconBig_ = static_cast<HICON>(LoadImageW(
        instance_, MAKEINTRESOURCEW(101), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON),
        LR_SHARED));
    iconSmall_ = static_cast<HICON>(LoadImageW(
        instance_, MAKEINTRESOURCEW(101), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
        LR_SHARED));
    if (!iconBig_) {
        iconBig_ = LoadIconW(nullptr, IDI_APPLICATION);
    }
    if (!iconSmall_) {
        iconSmall_ = iconBig_;
    }

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &MainWindow::windowProc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = instance_;
    windowClass.hIcon = iconBig_;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = backgroundBrush_;
    windowClass.lpszMenuName = nullptr;
    windowClass.lpszClassName = kWindowClass;
    windowClass.hIconSm = iconSmall_;
    if (RegisterClassExW(&windowClass) == 0) {
        return 1;
    }

    RECT rect{0, 0, px(1180), px(780)};
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU |
                        WS_MINIMIZEBOX;
    AdjustWindowRectEx(&rect, style, TRUE, 0);
    const int width = rect.right - rect.left;
    const int height = rect.bottom - rect.top;
    const int x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
    const int y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
    hwnd_ = CreateWindowExW(0, kWindowClass, kWindowTitle, style, x, y,
                            width, height, nullptr, nullptr, instance_, this);
    if (!hwnd_) {
        return 1;
    }
    ShowWindow(hwnd_, showCommand);
    UpdateWindow(hwnd_);
    if (!startupWarning.empty()) {
        MessageBoxW(hwnd_, startupWarning.c_str(), L"数据加载提示",
                    MB_OK | MB_ICONWARNING);
    }

    ACCEL keys[4] = {
        {FVIRTKEY | FCONTROL, 'S', IDM_SAVE},
        {FVIRTKEY | FCONTROL, 'E', IDM_EXPORT},
        {FVIRTKEY, VK_F5, IDM_RELOAD},
        {FVIRTKEY, VK_F1, IDM_HELP}};
    accelerator_ = CreateAcceleratorTableW(keys, 4);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (accelerator_ == nullptr ||
            !TranslateAcceleratorW(hwnd_, accelerator_, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return static_cast<int>(message.wParam);
}

LRESULT CALLBACK MainWindow::windowProc(HWND hwnd, UINT message,
                                        WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        const auto* create =
            reinterpret_cast<const CREATESTRUCTW*>(lParam);
        auto* self = static_cast<MainWindow*>(create->lpCreateParams);
        if (self != nullptr) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                              reinterpret_cast<LONG_PTR>(self));
            self->hwnd_ = hwnd;
        }
    }
    auto* self = reinterpret_cast<MainWindow*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self != nullptr) {
        return self->handleMessage(hwnd, message, wParam, lParam);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT MainWindow::handleMessage(HWND hwnd, UINT message, WPARAM wParam,
                                  LPARAM lParam) {
    switch (message) {
    case WM_CREATE: {
        if (!createFonts()) {
            return -1;
        }
        createMenu();
        if (!createControls()) {
            return -1;
        }
        guarded([this] { refreshAll(); });
        updateHint();
        setStatus(u8"就绪：所有修改都会自动保存到 data 文件夹");
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC hdc = BeginPaint(hwnd, &paint);
        RECT client{};
        GetClientRect(hwnd, &client);
        const int headerHeight = px(kHeaderHeight);
        TRIVERTEX vertex[2] = {
            {0, 0, 0x1717, 0x3E3E, 0x7A7A, 0xFFFF},
            {client.right, headerHeight, 0x2B2B, 0x8383, 0xB8B8, 0xFFFF}};
        GRADIENT_RECT gradient{0, 1};
        if (!GradientFill(hdc, vertex, 2, &gradient, 1,
                          GRADIENT_FILL_RECT_H)) {
            RECT fallback{0, 0, client.right, headerHeight};
            HBRUSH brush = CreateSolidBrush(RGB(23, 62, 122));
            FillRect(hdc, &fallback, brush);
            DeleteObject(brush);
        }

        const int savedMode = SetBkMode(hdc, TRANSPARENT);
        HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, fontTitle_));
        SetTextColor(hdc, RGB(255, 255, 255));
        RECT titleRect{px(34), px(12), px(620), px(54)};
        DrawTextW(hdc, L"志愿时长管理系统", -1, &titleRect,
                  DT_LEFT | DT_SINGLELINE | DT_VCENTER);

        SelectObject(hdc, fontSubtitle_);
        SetTextColor(hdc, RGB(198, 224, 246));
        RECT subtitleRect{px(36), px(56), px(680), px(84)};
        DrawTextW(
            hdc,
            L"Volunteer Hours Management System  ·  记录每一份志愿时长",
            -1, &subtitleRect, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

        SelectObject(hdc, fontSummary_);
        SetTextColor(hdc, RGB(255, 255, 255));
        RECT line1Rect{client.right - px(500), px(16),
                       client.right - px(30), px(48)};
        DrawTextW(hdc, headerLine1_.c_str(), -1, &line1Rect,
                  DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
        SetTextColor(hdc, RGB(255, 224, 130));
        RECT line2Rect{client.right - px(500), px(50),
                       client.right - px(30), px(84)};
        DrawTextW(hdc, headerLine2_.c_str(), -1, &line2Rect,
                  DT_RIGHT | DT_SINGLELINE | DT_VCENTER);

        SelectObject(hdc, oldFont);
        SetBkMode(hdc, savedMode);
        EndPaint(hwnd, &paint);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = reinterpret_cast<HDC>(wParam);
        HWND control = reinterpret_cast<HWND>(lParam);
        if (control == statusLabel_) {
            SetTextColor(hdc, statusColor_);
        } else {
            SetTextColor(hdc, RGB(55, 65, 81));
        }
        SetBkMode(hdc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(backgroundBrush_);
    }
    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        switch (id) {
        case IDM_EXIT:
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return 0;
        case IDM_ABOUT:
            guarded([this] { showAbout(); });
            return 0;
        case IDM_HELP:
            showHelp();
            return 0;
        case IDM_SAVE:
            guarded([this] {
                service_.save();
                setStatus(u8"数据已保存到本地 data 文件夹");
            });
            return 0;
        case IDM_RELOAD:
            guarded([this] {
                service_.load();
                refreshAll();
                setStatus(u8"已从数据文件重新加载");
            });
            return 0;
        case IDM_EXPORT:
            guarded([this] { onExportReport(); });
            return 0;
        case IDC_BTN_V_ADD:
            guarded([this] { onAddVolunteer(); });
            return 0;
        case IDC_BTN_V_UPDATE:
            guarded([this] { onUpdateVolunteer(); });
            return 0;
        case IDC_BTN_V_DELETE:
            guarded([this] { onDeleteVolunteer(); });
            return 0;
        case IDC_BTN_V_CLEAR:
            clearVolunteerForm();
            setStatus(u8"已清空志愿者表单");
            return 0;
        case IDC_BTN_A_ADD:
            guarded([this] { onAddActivity(); });
            return 0;
        case IDC_BTN_A_UPDATE:
            guarded([this] { onUpdateActivity(); });
            return 0;
        case IDC_BTN_A_DELETE:
            guarded([this] { onDeleteActivity(); });
            return 0;
        case IDC_BTN_A_CLEAR:
            clearActivityForm();
            setStatus(u8"已清空活动表单");
            return 0;
        case IDC_BTN_R_ADD:
            guarded([this] { onAddRecord(); });
            return 0;
        case IDC_BTN_R_DELETE:
            guarded([this] { onDeleteRecord(); });
            return 0;
        case IDC_BTN_R_CLEAR:
            clearRecordForm();
            setStatus(u8"已清空记录表单");
            return 0;
        case IDC_BTN_STAT_REFRESH:
            guarded([this] {
                refreshAll();
                setStatus(u8"统计信息已刷新");
            });
            return 0;
        case IDC_BTN_STAT_EXPORT:
            guarded([this] { onExportReport(); });
            return 0;
        default:
            break;
        }
        return 0;
    }
    case WM_NOTIFY: {
        auto* header = reinterpret_cast<NMHDR*>(lParam);
        if (header->hwndFrom == tab_ && header->code == TCN_SELCHANGE) {
            guarded([this] { onTabChanged(); });
            return 0;
        }
        if (header->code == LVN_ITEMCHANGED) {
            auto* info = reinterpret_cast<const NMLISTVIEW*>(lParam);
            const bool newlySelected =
                (info->uChanged & LVIF_STATE) != 0 &&
                (info->uNewState & LVIS_SELECTED) != 0 &&
                (info->uOldState & LVIS_SELECTED) == 0;
            if (newlySelected) {
                const int row = info->iItem;
                if (header->hwndFrom == lvVolunteer_) {
                    guarded([this, row] { onVolunteerSelected(row); });
                } else if (header->hwndFrom == lvActivity_) {
                    guarded([this, row] { onActivitySelected(row); });
                } else if (header->hwndFrom == lvRecord_) {
                    guarded([this, row] { onRecordSelected(row); });
                }
            }
            return 0;
        }
        return 0;
    }
    case WM_CLOSE:
        try {
            service_.save();
            DestroyWindow(hwnd);
        } catch (const std::exception& error) {
            const std::wstring text =
                L"保存数据失败：\n" + utf8ToWide(error.what()) +
                L"\n\n仍要退出吗？未保存的修改将会丢失。";
            if (MessageBoxW(hwnd, text.c_str(), L"保存失败",
                            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) ==
                IDYES) {
                DestroyWindow(hwnd);
            }
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

bool MainWindow::createFonts() {
    const auto makeFont = [this](int pointSize, int weight) -> HFONT {
        LOGFONTW logFont{};
        logFont.lfHeight = -MulDiv(pointSize, dpi_, 72);
        logFont.lfWeight = weight;
        logFont.lfCharSet = DEFAULT_CHARSET;
        logFont.lfOutPrecision = OUT_DEFAULT_PRECIS;
        logFont.lfClipPrecision = CLIP_DEFAULT_PRECIS;
        logFont.lfQuality = CLEARTYPE_QUALITY;
        logFont.lfPitchAndFamily = DEFAULT_PITCH | FF_SWISS;
        lstrcpynW(logFont.lfFaceName, L"Microsoft YaHei UI",
                  LF_FACESIZE);
        return CreateFontIndirectW(&logFont);
    };
    fontUi_ = makeFont(10, FW_NORMAL);
    fontBold_ = makeFont(10, FW_BOLD);
    fontBody_ = makeFont(11, FW_NORMAL);
    fontSummary_ = makeFont(12, FW_SEMIBOLD);
    fontTitle_ = makeFont(23, FW_BOLD);
    fontSubtitle_ = makeFont(9, FW_NORMAL);
    return fontUi_ != nullptr && fontBold_ != nullptr &&
           fontBody_ != nullptr && fontSummary_ != nullptr &&
           fontTitle_ != nullptr && fontSubtitle_ != nullptr;
}

void MainWindow::createMenu() {
    menu_ = CreateMenu();
    HMENU fileMenu = CreatePopupMenu();
    AppendMenuW(fileMenu, MF_STRING, IDM_SAVE, L"保存数据(&S)\tCtrl+S");
    AppendMenuW(fileMenu, MF_STRING, IDM_RELOAD,
                L"重新加载数据(&R)\tF5");
    AppendMenuW(fileMenu, MF_STRING, IDM_EXPORT,
                L"导出统计报表(&E)...\tCtrl+E");
    AppendMenuW(fileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(fileMenu, MF_STRING, IDM_EXIT, L"退出(&X)");
    AppendMenuW(menu_, MF_POPUP, reinterpret_cast<UINT_PTR>(fileMenu),
                L"文件(&F)");

    HMENU helpMenu = CreatePopupMenu();
    AppendMenuW(helpMenu, MF_STRING, IDM_HELP, L"使用说明(&U)\tF1");
    AppendMenuW(helpMenu, MF_STRING, IDM_ABOUT, L"关于(&A)");
    AppendMenuW(menu_, MF_POPUP, reinterpret_cast<UINT_PTR>(helpMenu),
                L"帮助(&H)");
    SetMenu(hwnd_, menu_);
}

HWND MainWindow::addTabControl(int tab, HWND control) {
    if (control != nullptr && tab >= 0 && tab < 5) {
        tabControls_[tab].push_back(control);
    }
    return control;
}

HWND MainWindow::addList(int tab, int id, int x, int y, int width,
                         int height) {
    HWND list = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS,
        px(x), px(y), px(width), px(height), hwnd_, controlId(id), instance_,
        nullptr);
    if (list != nullptr) {
        ListView_SetExtendedListViewStyle(
            list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |
                      LVS_EX_DOUBLEBUFFER);
        SetWindowTheme(list, L"Explorer", nullptr);
        SendMessageW(list, WM_SETFONT,
                     reinterpret_cast<WPARAM>(fontUi_), TRUE);
    }
    return addTabControl(tab, list);
}

HWND MainWindow::addLabel(int tab, int id, const std::wstring& text, int x,
                          int y, int width, int height, DWORD style,
                          HFONT font) {
    HWND label = CreateWindowExW(
        0, L"STATIC", text.c_str(), WS_CHILD | WS_VISIBLE | style, px(x),
        px(y), px(width), px(height), hwnd_, controlId(id), instance_,
        nullptr);
    if (label != nullptr) {
        SendMessageW(label, WM_SETFONT,
                     reinterpret_cast<WPARAM>(font != nullptr ? font
                                                              : fontUi_),
                     TRUE);
    }
    return addTabControl(tab, label);
}

HWND MainWindow::addEdit(int tab, int id, int x, int y, int width,
                         int height, DWORD style) {
    HWND edit = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | style,
        px(x), px(y), px(width), px(height), hwnd_, controlId(id),
        instance_, nullptr);
    if (edit != nullptr) {
        SendMessageW(edit, EM_SETMARGINS,
                     EC_LEFTMARGIN | EC_RIGHTMARGIN,
                     MAKELPARAM(px(6), px(6)));
        SendMessageW(edit, WM_SETFONT,
                     reinterpret_cast<WPARAM>(fontUi_), TRUE);
    }
    return addTabControl(tab, edit);
}

HWND MainWindow::addButton(int tab, int id, const std::wstring& text, int x,
                           int y, int width, int height) {
    HWND button = CreateWindowExW(
        0, L"BUTTON", text.c_str(),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, px(x), px(y),
        px(width), px(height), hwnd_, controlId(id), instance_, nullptr);
    if (button != nullptr) {
        SendMessageW(button, WM_SETFONT,
                     reinterpret_cast<WPARAM>(fontUi_), TRUE);
    }
    return addTabControl(tab, button);
}

HWND MainWindow::addCombo(int tab, int id, int x, int y, int width,
                          int height) {
    HWND combo = CreateWindowExW(
        0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        px(x), px(y), px(width), px(height), hwnd_, controlId(id), instance_,
        nullptr);
    if (combo != nullptr) {
        SendMessageW(combo, WM_SETFONT,
                     reinterpret_cast<WPARAM>(fontUi_), TRUE);
        SendMessageW(combo, CB_SETITEMHEIGHT,
                     static_cast<WPARAM>(-1), px(24));
        SendMessageW(combo, CB_SETITEMHEIGHT, 0, px(22));
        SendMessageW(combo, CB_SETDROPPEDWIDTH, px(360), 0);
    }
    return addTabControl(tab, combo);
}

HWND MainWindow::addGroup(int tab, const std::wstring& text, int x, int y,
                          int width, int height) {
    HWND group = CreateWindowExW(
        0, L"BUTTON", text.c_str(),
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, px(x), px(y), px(width),
        px(height), hwnd_, controlId(0), instance_, nullptr);
    if (group != nullptr) {
        SendMessageW(group, WM_SETFONT,
                     reinterpret_cast<WPARAM>(fontBold_), TRUE);
    }
    return addTabControl(tab, group);
}

void MainWindow::addColumn(HWND list, const wchar_t* title, int width,
                           int format) {
    LVCOLUMNW column{};
    column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
    column.fmt = format;
    column.cx = px(width);
    column.pszText = const_cast<wchar_t*>(title);
    const int count = Header_GetItemCount(ListView_GetHeader(list));
    ListView_InsertColumn(list, count, &column);
}

bool MainWindow::createControls() {
    tab_ = CreateWindowExW(
        0, WC_TABCONTROLW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | TCS_TABS | TCS_FOCUSNEVER,
        px(20), px(104), px(1140), px(662), hwnd_, controlId(IDC_TAB),
        instance_, nullptr);
    if (tab_ == nullptr) {
        return false;
    }
    SetWindowTheme(tab_, L"Explorer", nullptr);
    SendMessageW(tab_, WM_SETFONT, reinterpret_cast<WPARAM>(fontUi_), TRUE);
    const wchar_t* tabNames[4] = {L"志愿者管理", L"活动管理", L"时长记录",
                                  L"统计报表"};
    for (int i = 0; i < 4; ++i) {
        TCITEMW item{};
        item.mask = TCIF_TEXT;
        item.pszText = const_cast<wchar_t*>(tabNames[i]);
        TabCtrl_InsertItem(tab_, i, &item);
    }

    // ================= 志愿者管理 =================
    lvVolunteer_ = addList(0, IDC_LV_VOLUNTEER, 40, 148, 760, 486);
    addColumn(lvVolunteer_, L"编号", 70);
    addColumn(lvVolunteer_, L"学号", 105);
    addColumn(lvVolunteer_, L"姓名", 90);
    addColumn(lvVolunteer_, L"手机号", 125);
    addColumn(lvVolunteer_, L"专业", 215);
    addColumn(lvVolunteer_, L"累计时长（小时）", 120, LVCFMT_RIGHT);

    addGroup(0, L"志愿者信息", 816, 148, 320, 486);
    addLabel(0, 0, L"学号", 832, 190, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edStudentNo_ = addEdit(0, IDC_ED_STUDENTNO, 932, 190, 190, 28);
    addLabel(0, 0, L"姓名", 832, 233, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edName_ = addEdit(0, IDC_ED_NAME, 932, 233, 190, 28);
    addLabel(0, 0, L"手机号", 832, 276, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edPhone_ = addEdit(0, IDC_ED_PHONE, 932, 276, 190, 28);
    addLabel(0, 0, L"专业", 832, 319, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edMajor_ = addEdit(0, IDC_ED_MAJOR, 932, 319, 190, 28);
    addLabel(0, 0, L"提示：累计时长由时长记录自动汇总。\n选中列表中的一行可载入信息进行修改。",
             832, 366, 288, 50, SS_LEFT);
    addButton(0, IDC_BTN_V_ADD, L"添加", 836, 520, 134, 36);
    addButton(0, IDC_BTN_V_UPDATE, L"更新", 982, 520, 134, 36);
    addButton(0, IDC_BTN_V_DELETE, L"删除", 836, 564, 134, 36);
    addButton(0, IDC_BTN_V_CLEAR, L"清空", 982, 564, 134, 36);

    // ================= 活动管理 =================
    lvActivity_ = addList(1, IDC_LV_ACTIVITY, 40, 148, 760, 486);
    addColumn(lvActivity_, L"编号", 65);
    addColumn(lvActivity_, L"活动名称", 185);
    addColumn(lvActivity_, L"类别", 60);
    addColumn(lvActivity_, L"日期", 100);
    addColumn(lvActivity_, L"地点", 145);
    addColumn(lvActivity_, L"单人时长", 80, LVCFMT_RIGHT);
    addColumn(lvActivity_, L"已报名/上限", 105);

    addGroup(1, L"活动信息", 816, 148, 320, 486);
    addLabel(1, 0, L"活动名称", 832, 190, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edActTitle_ = addEdit(1, IDC_ED_ACT_TITLE, 932, 190, 190, 28);
    addLabel(1, 0, L"类别", 832, 232, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    cbActCategory_ =
        addCombo(1, IDC_CB_ACT_CATEGORY, 932, 232, 190, 200);
    ComboBox_AddString(cbActCategory_, L"校内");
    ComboBox_AddString(cbActCategory_, L"校外");
    ComboBox_SetCurSel(cbActCategory_, 0);
    addLabel(1, 0, L"日期", 832, 274, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edActDate_ = addEdit(1, IDC_ED_ACT_DATE, 932, 274, 190, 28);
    addLabel(1, 0, L"地点", 832, 316, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edActPlace_ = addEdit(1, IDC_ED_ACT_PLACE, 932, 316, 190, 28);
    addLabel(1, 0, L"时长(小时)", 832, 358, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edActHours_ = addEdit(1, IDC_ED_ACT_HOURS, 932, 358, 190, 28);
    addLabel(1, 0, L"人数上限", 832, 400, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edActCapacity_ =
        addEdit(1, IDC_ED_ACT_CAPACITY, 932, 400, 190, 28);
    addLabel(1, 0,
             L"日期格式 YYYY-MM-DD；单人时长为 0.5～24 小时且按 0.5 递增；人数上限 1～500。",
             832, 444, 288, 56, SS_LEFT);
    addButton(1, IDC_BTN_A_ADD, L"添加", 836, 520, 134, 36);
    addButton(1, IDC_BTN_A_UPDATE, L"更新", 982, 520, 134, 36);
    addButton(1, IDC_BTN_A_DELETE, L"删除", 836, 564, 134, 36);
    addButton(1, IDC_BTN_A_CLEAR, L"清空", 982, 564, 134, 36);

    // ================= 时长记录 =================
    lvRecord_ = addList(2, IDC_LV_RECORD, 40, 148, 760, 486);
    addColumn(lvRecord_, L"编号", 60);
    addColumn(lvRecord_, L"志愿者", 80);
    addColumn(lvRecord_, L"学号", 100);
    addColumn(lvRecord_, L"活动", 180);
    addColumn(lvRecord_, L"时长(小时)", 80, LVCFMT_RIGHT);
    addColumn(lvRecord_, L"日期", 100);
    addColumn(lvRecord_, L"备注", 145);

    addGroup(2, L"录入时长记录", 816, 148, 320, 486);
    addLabel(2, 0, L"志愿者", 832, 190, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    cbRecVolunteer_ =
        addCombo(2, IDC_CB_REC_VOLUNTEER, 932, 190, 190, 220);
    addLabel(2, 0, L"活动", 832, 236, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    cbRecActivity_ =
        addCombo(2, IDC_CB_REC_ACTIVITY, 932, 236, 190, 220);
    addLabel(2, 0, L"备注", 832, 282, 94, 28,
             SS_LEFT | SS_CENTERIMAGE);
    edRecNote_ = addEdit(2, IDC_ED_REC_NOTE, 932, 282, 190, 28);
    addLabel(2, 0,
             L"录入说明：\n1. 选择一名志愿者和一个活动；\n2. 时长和日期自动取自所选活动；\n3. 同一志愿者不能重复报名同一活动，报名人数不能超过活动上限。\n4. 在左侧列表选中一条记录后，可点击“删除记录”将其移除。",
             832, 330, 288, 130, SS_LEFT);
    addButton(2, IDC_BTN_R_ADD, L"添加记录", 836, 520, 280, 36);
    addButton(2, IDC_BTN_R_DELETE, L"删除记录", 836, 564, 134, 36);
    addButton(2, IDC_BTN_R_CLEAR, L"清空", 982, 564, 134, 36);

    // ================= 统计报表 =================
    lvRank_ = addList(3, IDC_LV_RANK, 40, 148, 700, 486);
    addColumn(lvRank_, L"排名", 55, LVCFMT_CENTER);
    addColumn(lvRank_, L"编号", 70);
    addColumn(lvRank_, L"学号", 100);
    addColumn(lvRank_, L"姓名", 85);
    addColumn(lvRank_, L"专业", 185);
    addColumn(lvRank_, L"累计时长（小时）", 120, LVCFMT_RIGHT);
    addColumn(lvRank_, L"记录数", 70, LVCFMT_RIGHT);

    addGroup(3, L"总体概览", 760, 148, 376, 486);
    lblOverview_ = addLabel(3, IDC_STATIC_OVERVIEW, L"", 784, 194, 328, 300,
                            SS_LEFT, fontBody_);
    addButton(3, IDC_BTN_STAT_REFRESH, L"刷新统计", 784, 564, 158, 36);
    addButton(3, IDC_BTN_STAT_EXPORT, L"导出报表", 954, 564, 158, 36);

    hintLabel_ = addLabel(4, IDC_LBL_HINT, L"", 42, 646, 1090, 22,
                          SS_LEFT | SS_CENTERIMAGE);
    statusLabel_ = addLabel(4, IDC_LBL_STATUS, L"", 42, 676, 1090, 24,
                            SS_LEFT | SS_CENTERIMAGE);

    showTab(0);
    return lvVolunteer_ != nullptr && lvActivity_ != nullptr &&
           lvRecord_ != nullptr && lvRank_ != nullptr &&
           edStudentNo_ != nullptr && edName_ != nullptr &&
           edPhone_ != nullptr && edMajor_ != nullptr &&
           edActTitle_ != nullptr && cbActCategory_ != nullptr &&
           edActDate_ != nullptr && edActPlace_ != nullptr &&
           edActHours_ != nullptr && edActCapacity_ != nullptr &&
           cbRecVolunteer_ != nullptr && cbRecActivity_ != nullptr &&
           edRecNote_ != nullptr && lblOverview_ != nullptr &&
           hintLabel_ != nullptr && statusLabel_ != nullptr;
}

void MainWindow::showTab(int tab) {
    if (tab < 0 || tab > 3) {
        return;
    }
    currentTab_ = tab;
    for (int i = 0; i < 4; ++i) {
        for (HWND control : tabControls_[i]) {
            ShowWindow(control, i == tab ? SW_SHOW : SW_HIDE);
        }
    }
    updateHint();
}

void MainWindow::updateHint() {
    std::wstring text;
    switch (currentTab_) {
    case 0:
        text = L"共 " +
               std::to_wstring(service_.volunteers().size()) +
               L" 名志愿者 · 点击列表中的一行载入右侧表单，修改后点击“更新”";
        break;
    case 1:
        text = L"共 " + std::to_wstring(service_.activities().size()) +
               L" 个活动 · 日期格式 YYYY-MM-DD，单人时长 0.5～24 小时";
        break;
    case 2:
        text = L"共 " + std::to_wstring(service_.records().size()) +
               L" 条记录 · 时长与日期自动取自活动，同一志愿者不可重复报名同一活动";
        break;
    default:
        text = L"时长排行榜按累计时长降序排列，时长相同按记录数和学号排序";
        break;
    }
    SetWindowTextW(hintLabel_, text.c_str());
}

void MainWindow::setStatus(const std::string& message, bool success) {
    statusColor_ = success ? RGB(22, 101, 52) : RGB(185, 28, 28);
    SetWindowTextW(statusLabel_, utf8ToWide(message).c_str());
    InvalidateRect(statusLabel_, nullptr, TRUE);
}

void MainWindow::showError(const std::string& message) {
    if (hwnd_ != nullptr) {
        MessageBoxW(hwnd_, utf8ToWide(message).c_str(), L"操作未完成",
                    MB_OK | MB_ICONWARNING);
    }
    setStatus(message, false);
}

void MainWindow::showInfo(const std::wstring& message) {
    MessageBoxW(hwnd_, message.c_str(), L"提示", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::showAbout() {
    const std::wstring dataDir = service_.dataDir().wstring();
    const std::wstring text =
        L"志愿时长管理系统  v1.0\n\n"
        L"课程大作业 · 小组成员：李泽楷、沈亿涛\n"
        L"开发技术：C++17、Win32 图形界面、文件流持久化\n\n"
        L"数据文件目录：\n" +
        dataDir;
    MessageBoxW(hwnd_, text.c_str(), L"关于", MB_OK | MB_ICONINFORMATION);
}

void MainWindow::showHelp() {
    const std::wstring text =
        L"志愿时长管理系统 · 使用说明\n\n"
        L"1. 志愿者管理：填写学号、姓名、手机号和专业，点击“添加”；"
        L"选中列表中的一行可载入信息，修改后点击“更新”；“删除”会同时删除该志愿者的时长记录。\n\n"
        L"2. 活动管理：维护活动名称、类别、日期、地点、单人时长和人数上限。"
        L"日期格式为 YYYY-MM-DD；单人时长为 0.5～24 小时且为 0.5 的倍数；人数上限为 1～500。\n\n"
        L"3. 时长记录：先从下拉框选择志愿者和活动，再点击“添加记录”。"
        L"时长与日期自动取自活动；同一志愿者不能重复报名同一活动，报名人数不能超过活动上限。"
        L"在列表中选中记录后点击“删除记录”可移除记录。\n\n"
        L"4. 统计报表：查看总体概览和时长排行榜；点击“导出报表”可将统计结果保存为 CSV 文件，"
        L"用 Excel 打开即可查看。\n\n"
        L"5. 数据会自动保存到 data 文件夹。也可以使用“文件”菜单手动保存、重新加载或导出报表。"
        L"快捷键：Ctrl+S 保存，F5 重新加载，Ctrl+E 导出报表，F1 打开本说明。";
    MessageBoxW(hwnd_, text.c_str(), L"使用说明",
                MB_OK | MB_ICONINFORMATION);
}

void MainWindow::onExportReport() {
    wchar_t fileName[MAX_PATH] = L"志愿时长统计报表.csv";
    const wchar_t filter[] =
        L"CSV 文件 (*.csv)\0*.csv\0所有文件 (*.*)\0*.*\0\0";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = hwnd_;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = fileName;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrDefExt = L"csv";
    dialog.nFilterIndex = 1;
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST |
                   OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    dialog.lpstrTitle = L"导出统计报表";
    if (!GetSaveFileNameW(&dialog)) {
        return;
    }
    const std::filesystem::path path(fileName);
    ReportWriter writer(service_);
    writer.exportCsv(path);
    setStatus(u8"统计报表已导出：" + wideToUtf8(path.wstring()));
    const std::wstring message =
        L"统计报表已成功导出：\n" + path.wstring();
    MessageBoxW(hwnd_, message.c_str(), L"导出成功",
                MB_OK | MB_ICONINFORMATION);
}

std::string MainWindow::textOf(HWND edit) const {
    const int length = GetWindowTextLengthW(edit);
    std::wstring buffer(static_cast<std::size_t>(length) + 1, L'\0');
    GetWindowTextW(edit, &buffer[0], length + 1);
    buffer.resize(static_cast<std::size_t>(length));
    return wideToUtf8(buffer);
}

void MainWindow::setEditText(HWND edit, const std::string& text) const {
    SetWindowTextW(edit, utf8ToWide(text).c_str());
}

int MainWindow::comboIndex(HWND combo) const {
    const LRESULT selection = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selection == CB_ERR) {
        return -1;
    }
    const LRESULT data =
        SendMessageW(combo, CB_GETITEMDATA, static_cast<WPARAM>(selection), 0);
    if (data == CB_ERR) {
        return -1;
    }
    return static_cast<int>(data);
}

void MainWindow::insertRow(HWND list, int row, long index,
                           const std::vector<std::wstring>& columns) {
    if (columns.empty()) {
        return;
    }
    LVITEMW item{};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = row;
    item.pszText = const_cast<wchar_t*>(columns[0].c_str());
    item.lParam = static_cast<LPARAM>(index);
    ListView_InsertItem(list, &item);
    for (int column = 1; column < static_cast<int>(columns.size());
         ++column) {
        ListView_SetItemText(list, row, column,
                             const_cast<wchar_t*>(
                                 columns[static_cast<std::size_t>(column)]
                                     .c_str()));
    }
}

void MainWindow::refreshHeader() {
    headerLine1_ =
        L"志愿者 " + std::to_wstring(service_.volunteers().size()) +
        L" 人   ·   活动 " + std::to_wstring(service_.activities().size()) +
        L" 个   ·   记录 " + std::to_wstring(service_.records().size()) +
        L" 条";
    headerLine2_ =
        L"累计志愿时长：" + hoursText(service_.totalHours()) + L" 小时";
    RECT rect{};
    GetClientRect(hwnd_, &rect);
    rect.bottom = px(kHeaderHeight);
    InvalidateRect(hwnd_, &rect, FALSE);
}

void MainWindow::refreshVolunteers() {
    ListView_DeleteAllItems(lvVolunteer_);
    int row = 0;
    for (const auto& volunteer : service_.volunteers()) {
        const std::vector<std::wstring> columns = {
            utf8ToWide(volunteer.id()),
            utf8ToWide(volunteer.studentNo()),
            utf8ToWide(volunteer.name()),
            utf8ToWide(volunteer.phone()),
            utf8ToWide(volunteer.major()),
            hoursText(service_.hoursOf(volunteer.id()))};
        insertRow(lvVolunteer_, row, static_cast<long>(row), columns);
        ++row;
    }
    clearVolunteerForm();
}

void MainWindow::refreshActivities() {
    ListView_DeleteAllItems(lvActivity_);
    int row = 0;
    for (const auto& activity : service_.activities()) {
        const int enrolled = service_.enrolledCount(activity.id());
        const std::vector<std::wstring> columns = {
            utf8ToWide(activity.id()),
            utf8ToWide(activity.title()),
            utf8ToWide(activity.category()),
            utf8ToWide(activity.date()),
            utf8ToWide(activity.place()),
            hoursText(activity.hoursPerPerson()),
            std::to_wstring(enrolled) + L" / " +
                std::to_wstring(activity.capacity())};
        insertRow(lvActivity_, row, static_cast<long>(row), columns);
        ++row;
    }
    clearActivityForm();
}

void MainWindow::refreshRecords() {
    ListView_DeleteAllItems(lvRecord_);
    int row = 0;
    for (const auto& record : service_.records()) {
        const Volunteer& volunteer =
            service_.findVolunteer(record.volunteerId());
        const Activity& activity =
            service_.findActivity(record.activityId());
        const std::vector<std::wstring> columns = {
            utf8ToWide(record.id()),
            utf8ToWide(volunteer.name()),
            utf8ToWide(volunteer.studentNo()),
            utf8ToWide(activity.title()),
            hoursText(record.hours()),
            utf8ToWide(record.date()),
            utf8ToWide(record.note())};
        insertRow(lvRecord_, row, static_cast<long>(row), columns);
        ++row;
    }
    clearRecordForm();
}

void MainWindow::refreshCombos() {
    ComboBox_ResetContent(cbRecVolunteer_);
    ComboBox_ResetContent(cbRecActivity_);
    int index = 0;
    for (const auto& volunteer : service_.volunteers()) {
        const std::wstring label =
            utf8ToWide(volunteer.id() + u8"  " + volunteer.name() +
                       u8"  (" + volunteer.studentNo() + u8")");
        ComboBox_AddString(cbRecVolunteer_, label.c_str());
        ComboBox_SetItemData(cbRecVolunteer_, index,
                             static_cast<LPARAM>(index));
        ++index;
    }
    index = 0;
    for (const auto& activity : service_.activities()) {
        const std::wstring label = utf8ToWide(
            activity.id() + u8"  " + activity.title() + u8"  (" +
            formatHours(activity.hoursPerPerson()) + u8"h)");
        ComboBox_AddString(cbRecActivity_, label.c_str());
        ComboBox_SetItemData(cbRecActivity_, index,
                             static_cast<LPARAM>(index));
        ++index;
    }
    ComboBox_SetCurSel(cbRecVolunteer_,
                       ComboBox_GetCount(cbRecVolunteer_) > 0 ? 0 : -1);
    ComboBox_SetCurSel(cbRecActivity_,
                       ComboBox_GetCount(cbRecActivity_) > 0 ? 0 : -1);
}

void MainWindow::refreshStatistics() {
    ListView_DeleteAllItems(lvRank_);
    int row = 0;
    for (const auto& stat : service_.ranking()) {
        const std::vector<std::wstring> columns = {
            std::to_wstring(row + 1),
            utf8ToWide(stat.volunteer.id()),
            utf8ToWide(stat.volunteer.studentNo()),
            utf8ToWide(stat.volunteer.name()),
            utf8ToWide(stat.volunteer.major()),
            hoursText(stat.totalHours),
            std::to_wstring(stat.recordCount)};
        insertRow(lvRank_, row, static_cast<long>(row), columns);
        ++row;
    }

    const std::size_t volunteerCount = service_.volunteers().size();
    const double total = service_.totalHours();
    const double average = volunteerCount == 0
                               ? 0.0
                               : total / static_cast<double>(volunteerCount);
    const PopularActivity popular = service_.mostPopularActivity();
    std::wstring overview;
    overview += L"志愿者总数：" + std::to_wstring(volunteerCount) +
                L" 人\n";
    overview += L"活动总数：" +
                std::to_wstring(service_.activities().size()) + L" 个\n";
    overview += L"服务记录总数：" +
                std::to_wstring(service_.records().size()) + L" 条\n\n";
    overview += L"累计志愿时长：" + hoursText(total) + L" 小时\n";
    overview += L"人均志愿时长：" + hoursText(average) + L" 小时\n\n";
    overview += L"最受欢迎活动：\n";
    if (popular.count > 0) {
        overview += L"  " + utf8ToWide(popular.title) + L"\n  " +
                    std::to_wstring(popular.count) + L" 人报名";
    } else {
        overview += L"  暂无记录";
    }
    SetWindowTextW(lblOverview_, overview.c_str());
}

void MainWindow::refreshAll() {
    updatingUi_ = true;
    refreshVolunteers();
    refreshActivities();
    refreshRecords();
    refreshCombos();
    refreshStatistics();
    refreshHeader();
    updatingUi_ = false;
    updateHint();
}

void MainWindow::fillVolunteerForm(std::size_t index) {
    const Volunteer& volunteer = service_.volunteerAt(index);
    selectedVolunteerId_ = volunteer.id();
    setEditText(edStudentNo_, volunteer.studentNo());
    setEditText(edName_, volunteer.name());
    setEditText(edPhone_, volunteer.phone());
    setEditText(edMajor_, volunteer.major());
}

void MainWindow::fillActivityForm(std::size_t index) {
    const Activity& activity = service_.activityAt(index);
    selectedActivityId_ = activity.id();
    setEditText(edActTitle_, activity.title());
    ComboBox_SetCurSel(cbActCategory_,
                       activity.category() == u8"校外" ? 1 : 0);
    setEditText(edActDate_, activity.date());
    setEditText(edActPlace_, activity.place());
    setEditText(edActHours_, formatHours(activity.hoursPerPerson()));
    setEditText(edActCapacity_, std::to_string(activity.capacity()));
}

void MainWindow::clearVolunteerForm() {
    selectedVolunteerId_.clear();
    setEditText(edStudentNo_, "");
    setEditText(edName_, "");
    setEditText(edPhone_, "");
    setEditText(edMajor_, "");
    ListView_SetItemState(lvVolunteer_, -1, 0,
                          LVIS_SELECTED | LVIS_FOCUSED);
}

void MainWindow::clearActivityForm() {
    selectedActivityId_.clear();
    setEditText(edActTitle_, "");
    ComboBox_SetCurSel(cbActCategory_, 0);
    setEditText(edActDate_, "");
    setEditText(edActPlace_, "");
    setEditText(edActHours_, "");
    setEditText(edActCapacity_, "");
    ListView_SetItemState(lvActivity_, -1, 0,
                          LVIS_SELECTED | LVIS_FOCUSED);
}

void MainWindow::clearRecordForm() {
    selectedRecordId_.clear();
    setEditText(edRecNote_, "");
    ComboBox_SetCurSel(cbRecVolunteer_,
                       ComboBox_GetCount(cbRecVolunteer_) > 0 ? 0 : -1);
    ComboBox_SetCurSel(cbRecActivity_,
                       ComboBox_GetCount(cbRecActivity_) > 0 ? 0 : -1);
    ListView_SetItemState(lvRecord_, -1, 0,
                          LVIS_SELECTED | LVIS_FOCUSED);
}

void MainWindow::onAddVolunteer() {
    const std::string id = service_.addVolunteer(
        textOf(edStudentNo_), textOf(edName_), textOf(edPhone_),
        textOf(edMajor_));
    service_.save();
    refreshAll();
    setStatus(u8"已添加 " + service_.describeVolunteer(id));
}

void MainWindow::onUpdateVolunteer() {
    if (selectedVolunteerId_.empty()) {
        showInfo(L"请先在列表中选择要更新的志愿者。");
        return;
    }
    const std::string id = selectedVolunteerId_;
    service_.updateVolunteer(id, textOf(edStudentNo_), textOf(edName_),
                             textOf(edPhone_), textOf(edMajor_));
    service_.save();
    refreshAll();
    setStatus(u8"已更新 " + service_.describeVolunteer(id));
}

void MainWindow::onDeleteVolunteer() {
    if (selectedVolunteerId_.empty()) {
        showInfo(L"请先在列表中选择要删除的志愿者。");
        return;
    }
    const std::string id = selectedVolunteerId_;
    const Volunteer& volunteer = service_.findVolunteer(id);
    const int records = service_.recordCountForVolunteer(id);
    std::wstring message = L"确定要删除志愿者“" +
                           utf8ToWide(volunteer.name()) + L"”吗？\n";
    if (records > 0) {
        message += L"将同时删除其 " + std::to_wstring(records) +
                   L" 条时长记录。\n";
    }
    message += L"此操作不可撤销。";
    if (MessageBoxW(hwnd_, message.c_str(), L"确认删除",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    const std::string name = volunteer.name();
    service_.removeVolunteer(id);
    service_.save();
    refreshAll();
    setStatus(u8"已删除志愿者：" + name);
}

void MainWindow::onAddActivity() {
    const std::string category =
        ComboBox_GetCurSel(cbActCategory_) == 1 ? u8"校外" : u8"校内";
    const std::string id = service_.addActivity(
        textOf(edActTitle_), category, textOf(edActDate_),
        textOf(edActPlace_), textOf(edActHours_),
        textOf(edActCapacity_));
    service_.save();
    refreshAll();
    setStatus(u8"已添加活动 " + id + u8"（" +
              service_.findActivity(id).title() + u8"）");
}

void MainWindow::onUpdateActivity() {
    if (selectedActivityId_.empty()) {
        showInfo(L"请先在列表中选择要更新的活动。");
        return;
    }
    const std::string id = selectedActivityId_;
    const std::string category =
        ComboBox_GetCurSel(cbActCategory_) == 1 ? u8"校外" : u8"校内";
    service_.updateActivity(id, textOf(edActTitle_), category,
                            textOf(edActDate_), textOf(edActPlace_),
                            textOf(edActHours_),
                            textOf(edActCapacity_));
    service_.save();
    refreshAll();
    setStatus(u8"已更新活动 " + id + u8"（" +
              service_.findActivity(id).title() + u8"）");
}

void MainWindow::onDeleteActivity() {
    if (selectedActivityId_.empty()) {
        showInfo(L"请先在列表中选择要删除的活动。");
        return;
    }
    const std::string id = selectedActivityId_;
    const Activity& activity = service_.findActivity(id);
    const int records = service_.recordCountForActivity(id);
    std::wstring message = L"确定要删除活动“" +
                           utf8ToWide(activity.title()) + L"”吗？\n";
    if (records > 0) {
        message += L"将同时删除与该活动相关的 " +
                   std::to_wstring(records) + L" 条时长记录。\n";
    }
    message += L"此操作不可撤销。";
    if (MessageBoxW(hwnd_, message.c_str(), L"确认删除",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    const std::string title = activity.title();
    service_.removeActivity(id);
    service_.save();
    refreshAll();
    setStatus(u8"已删除活动：" + title);
}

void MainWindow::onAddRecord() {
    const int volunteerIndex = comboIndex(cbRecVolunteer_);
    const int activityIndex = comboIndex(cbRecActivity_);
    if (volunteerIndex < 0 || activityIndex < 0) {
        showInfo(L"请先选择志愿者和活动。\n如果下拉列表为空，请先添加志愿者和活动。");
        return;
    }
    const std::string volunteerId =
        service_.volunteerAt(static_cast<std::size_t>(volunteerIndex)).id();
    const std::string activityId =
        service_.activityAt(static_cast<std::size_t>(activityIndex)).id();
    const std::string id =
        service_.addRecord(volunteerId, activityId, textOf(edRecNote_));
    service_.save();
    refreshAll();
    setStatus(u8"已添加时长记录 " + id + u8"（" +
              service_.findVolunteer(volunteerId).name() + u8" · " +
              service_.findActivity(activityId).title() + u8"）");
}

void MainWindow::onDeleteRecord() {
    if (selectedRecordId_.empty()) {
        showInfo(L"请先在列表中选中要删除的时长记录。");
        return;
    }
    const std::string id = selectedRecordId_;
    const ServiceRecord& record = service_.findRecord(id);
    const std::wstring message =
        L"确定要删除时长记录 " + utf8ToWide(id) + L"（" +
        utf8ToWide(service_.findVolunteer(record.volunteerId()).name()) +
        L" · " +
        utf8ToWide(service_.findActivity(record.activityId()).title()) +
        L"）吗？\n此操作不可撤销。";
    if (MessageBoxW(hwnd_, message.c_str(), L"确认删除",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    service_.removeRecord(id);
    service_.save();
    refreshAll();
    setStatus(u8"已删除时长记录 " + id);
}

void MainWindow::onTabChanged() {
    const int selection = TabCtrl_GetCurSel(tab_);
    if (selection >= 0 && selection <= 3) {
        showTab(selection);
    }
}

void MainWindow::onVolunteerSelected(int row) {
    if (updatingUi_ || row < 0) {
        return;
    }
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!ListView_GetItem(lvVolunteer_, &item)) {
        return;
    }
    fillVolunteerForm(static_cast<std::size_t>(item.lParam));
}

void MainWindow::onActivitySelected(int row) {
    if (updatingUi_ || row < 0) {
        return;
    }
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!ListView_GetItem(lvActivity_, &item)) {
        return;
    }
    fillActivityForm(static_cast<std::size_t>(item.lParam));
}

void MainWindow::onRecordSelected(int row) {
    if (updatingUi_ || row < 0) {
        return;
    }
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!ListView_GetItem(lvRecord_, &item)) {
        return;
    }
    const ServiceRecord& record =
        service_.recordAt(static_cast<std::size_t>(item.lParam));
    selectedRecordId_ = record.id();
    setStatus(u8"已选中时长记录 " + selectedRecordId_ +
              u8"，点击“删除记录”可移除");
}

} // namespace vms
