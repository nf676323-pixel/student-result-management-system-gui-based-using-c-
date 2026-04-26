#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>

// ============================================================================
// CONSTANTS & DATA STRUCTURES
// ============================================================================

#define MAX_STUDENTS 10
#define MAX_SUBJECTS 5

// Control IDs
#define ID_BTN_ADD      101
#define ID_BTN_DISPLAY  102
#define ID_BTN_SEARCH   103
#define ID_BTN_UPDATE   104
#define ID_BTN_DELETE   105
#define ID_BTN_RESULT   106
#define ID_BTN_TOP      107
#define ID_BTN_EXPORT   108
#define ID_BTN_EXIT     109

// Input Field IDs - Step 1
#define ID_EDIT_ID          201
#define ID_EDIT_NAME        202
#define ID_EDIT_FNAME       203
#define ID_EDIT_DOB         204
#define ID_EDIT_ADDR        205
#define ID_EDIT_SEM         206
#define ID_EDIT_SUBJ_COUNT  207
#define ID_BTN_NEXT         208

// Input Field IDs - Step 2 (Subjects)
#define ID_BTN_FINISH       209
#define ID_EDIT_SUBJ_NAME_BASE 300
#define ID_EDIT_SUBJ_MARK_BASE 400
#define ID_EDIT_SUBJ_TCHR_BASE 500

struct Subject {
    std::wstring name;
    int marks;
    std::wstring teacher;
};

struct Student {
    int id;
    std::wstring name;
    std::wstring fatherName;
    std::wstring dob;
    std::wstring address;
    int semester;
    std::vector<Subject> subjects;
};

std::vector<Student> g_students;
HINSTANCE g_hInst;
HWND g_hMainWnd;

// Temporary storage for multi-step add process
Student g_tempStudent;
int g_tempSubjCount = 0;

// ============================================================================
// LOGIC & VALIDATION FUNCTIONS (Mirroring Assembly)
// ============================================================================

bool IsLeapYear(int year) {
    if (year % 4 != 0) return false;
    if (year % 100 != 0) return true;
    if (year % 400 == 0) return true;
    return false;
}

int GetMaxDays(int month, int year) {
    if (month == 2) {
        return IsLeapYear(year) ? 29 : 28;
    }
    if (month == 4 || month == 6 || month == 9 || month == 11) {
        return 30;
    }
    return 31;
}

bool ValidateDate(const std::wstring& date) {
    if (date.length() != 10) return false;
    if (date[2] != L'/' || date[5] != L'/') return false;

    try {
        // Check if characters are digits where expected
        for (int i = 0; i < 10; i++) {
            if (i == 2 || i == 5) continue;
            if (!iswdigit(date[i])) return false;
        }

        int day = std::stoi(date.substr(0, 2));
        int month = std::stoi(date.substr(3, 2));
        int year = std::stoi(date.substr(6, 4));

        if (year < 1900 || year > 2025) return false;
        if (month < 1 || month > 12) return false;
        if (day < 1 || day > GetMaxDays(month, year)) return false;

        return true;
    }
    catch (...) {
        return false;
    }
}

bool IsAlphaString(const std::wstring& str) {
    if (str.empty()) return false;
    for (wchar_t c : str) {
        if (!iswalpha(c) && c != L' ') return false;
    }
    return true;
}

bool IsNumber(const std::wstring& str) {
    if (str.empty()) return false;
    for (wchar_t c : str) {
        if (!iswdigit(c)) return false;
    }
    return true;
}

int FindStudentIndexById(int id) {
    for (size_t i = 0; i < g_students.size(); ++i) {
        if (g_students[i].id == id) return (int)i;
    }
    return -1;
}

std::wstring GetGrade(double avg) {
    if (avg >= 90) return L"A+";
    if (avg >= 80) return L"A";
    if (avg >= 70) return L"B";
    if (avg >= 60) return L"C";
    if (avg >= 50) return L"D";
    return L"F";
}

// ============================================================================
// GUI HELPER FUNCTIONS
// ============================================================================

void ShowError(const std::wstring& msg) {
    MessageBox(g_hMainWnd, msg.c_str(), L"Error", MB_ICONERROR | MB_OK);
}

void ShowInfo(const std::wstring& msg) {
    MessageBox(g_hMainWnd, msg.c_str(), L"Success", MB_ICONINFORMATION | MB_OK);
}

std::wstring GetWindowTextStr(HWND hwnd) {
    int len = GetWindowTextLength(hwnd);
    if (len == 0) return L"";
    std::vector<wchar_t> buf(len + 1);
    GetWindowText(hwnd, buf.data(), len + 1);
    return std::wstring(buf.data());
}

// ============================================================================
// DIALOG PROCEDURES
// ============================================================================

// --- STEP 2: ADD SUBJECTS DIALOG ---
LRESULT CALLBACK AddSubjectsProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::vector<HWND> subjNameEdits, subjMarkEdits, subjTchrEdits;

    switch (msg) {
    case WM_CREATE: {
        int y = 20;
        int h_ctrl = 25;

        CreateWindow(L"STATIC", L"Enter Subject Details:", WS_VISIBLE | WS_CHILD, 20, y, 200, h_ctrl, hwnd, NULL, g_hInst, NULL);
        y += 30;

        // Headers
        CreateWindow(L"STATIC", L"Subject Name", WS_VISIBLE | WS_CHILD, 20, y, 100, h_ctrl, hwnd, NULL, g_hInst, NULL);
        CreateWindow(L"STATIC", L"Marks", WS_VISIBLE | WS_CHILD, 130, y, 50, h_ctrl, hwnd, NULL, g_hInst, NULL);
        CreateWindow(L"STATIC", L"Teacher", WS_VISIBLE | WS_CHILD, 190, y, 100, h_ctrl, hwnd, NULL, g_hInst, NULL);
        y += 25;

        subjNameEdits.clear(); subjMarkEdits.clear(); subjTchrEdits.clear();

        for (int i = 0; i < g_tempSubjCount; i++) {
            std::wstring num = std::to_wstring(i + 1) + L".";
            CreateWindow(L"STATIC", num.c_str(), WS_VISIBLE | WS_CHILD, 5, y, 15, h_ctrl, hwnd, NULL, g_hInst, NULL);

            HWND hN = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER,
                20, y, 100, h_ctrl, hwnd, (HMENU)(UINT_PTR)(ID_EDIT_SUBJ_NAME_BASE + i), g_hInst, NULL);
            HWND hM = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER,
                130, y, 50, h_ctrl, hwnd, (HMENU)(UINT_PTR)(ID_EDIT_SUBJ_MARK_BASE + i), g_hInst, NULL);
            HWND hT = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER,
                190, y, 100, h_ctrl, hwnd, (HMENU)(UINT_PTR)(ID_EDIT_SUBJ_TCHR_BASE + i), g_hInst, NULL);

            subjNameEdits.push_back(hN);
            subjMarkEdits.push_back(hM);
            subjTchrEdits.push_back(hT);
            y += 30;
        }

        CreateWindow(L"BUTTON", L"Finish & Save", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            100, y + 10, 120, 30, hwnd, (HMENU)ID_BTN_FINISH, g_hInst, NULL);

        // Resize window based on content
        SetWindowPos(hwnd, NULL, 0, 0, 350, y + 90, SWP_NOMOVE | SWP_NOZORDER);
        break;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == ID_BTN_FINISH) {
            std::vector<Subject> subjects;
            for (int i = 0; i < g_tempSubjCount; ++i) {
                std::wstring subName = GetWindowTextStr(subjNameEdits[i]);
                std::wstring subMark = GetWindowTextStr(subjMarkEdits[i]);
                std::wstring subTchr = GetWindowTextStr(subjTchrEdits[i]);

                // Assembly Logic: Name (Letters/Spaces), Marks (0-100), Teacher (Letters/Spaces)
                if (subName.empty()) { ShowError(L"Subject Name cannot be empty."); return 0; }
                if (!IsAlphaString(subName)) { ShowError(L"Subject Name: Only letters and spaces allowed."); return 0; }

                if (subMark.empty()) { ShowError(L"Marks cannot be empty."); return 0; }
                int marks = std::stoi(subMark);
                if (marks < 0 || marks > 100) { ShowError(L"Marks must be between 0 and 100!"); return 0; }

                if (subTchr.empty()) { ShowError(L"Teacher Name cannot be empty."); return 0; }
                if (!IsAlphaString(subTchr)) { ShowError(L"Teacher Name: Only letters and spaces allowed."); return 0; }

                subjects.push_back({ subName, marks, subTchr });
            }

            // Save to global student list
            g_tempStudent.subjects = subjects;
            g_students.push_back(g_tempStudent);

            ShowInfo(L"Success! Student Added.");
            DestroyWindow(hwnd);
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}


// --- STEP 1: ADD STUDENT BASIC INFO ---
LRESULT CALLBACK AddStudentProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hId, hName, hFName, hDob, hAddr, hSem, hSubjCount;

    switch (msg) {
    case WM_CREATE: {
        int y = 20;
        int x_lbl = 20, x_edit = 150, w_edit = 200, h_ctrl = 25;

        auto CreateLabel = [&](const wchar_t* text, int y_pos) {
            CreateWindow(L"STATIC", text, WS_VISIBLE | WS_CHILD, x_lbl, y_pos, 120, h_ctrl, hwnd, NULL, g_hInst, NULL);
            };
        auto CreateEdit = [&](int id, int y_pos, bool number = false) {
            return CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | (number ? ES_NUMBER : 0),
                x_edit, y_pos, w_edit, h_ctrl, hwnd, (HMENU)(UINT_PTR)id, g_hInst, NULL);
            };

        CreateLabel(L"Student ID:", y); hId = CreateEdit(ID_EDIT_ID, y, true); y += 35;
        CreateLabel(L"Name:", y); hName = CreateEdit(ID_EDIT_NAME, y); y += 35;
        CreateLabel(L"Father Name:", y); hFName = CreateEdit(ID_EDIT_FNAME, y); y += 35;
        CreateLabel(L"DOB (DD/MM/YYYY):", y); hDob = CreateEdit(ID_EDIT_DOB, y); y += 35;
        CreateLabel(L"Address:", y); hAddr = CreateEdit(ID_EDIT_ADDR, y); y += 35;
        CreateLabel(L"Semester (1-8):", y); hSem = CreateEdit(ID_EDIT_SEM, y, true); y += 35;
        CreateLabel(L"Subject Count (1-5):", y); hSubjCount = CreateEdit(ID_EDIT_SUBJ_COUNT, y, true); y += 40;

        CreateWindow(L"BUTTON", L"Next >>", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            150, y + 10, 120, 30, hwnd, (HMENU)ID_BTN_NEXT, g_hInst, NULL);
        break;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == ID_BTN_NEXT) {
            if (g_students.size() >= MAX_STUDENTS) {
                ShowError(L"Database Full! (Max 10 students)");
                return 0;
            }

            // 1. Validate ID
            std::wstring sId = GetWindowTextStr(hId);
            if (sId.empty()) { ShowError(L"ID cannot be empty."); return 0; }
            int id = std::stoi(sId);
            if (FindStudentIndexById(id) != -1) { ShowError(L"Student ID already exists!"); return 0; }

            // 2. Validate Name
            std::wstring sName = GetWindowTextStr(hName);
            if (sName.empty()) { ShowError(L"Name cannot be empty."); return 0; }
            if (!IsAlphaString(sName)) { ShowError(L"Name: Only letters and spaces allowed."); return 0; }

            // 3. Validate Father Name
            std::wstring sFName = GetWindowTextStr(hFName);
            if (sFName.empty()) { ShowError(L"Father Name cannot be empty."); return 0; }
            if (!IsAlphaString(sFName)) { ShowError(L"Father Name: Only letters and spaces allowed."); return 0; }

            // 4. Validate DOB
            std::wstring sDob = GetWindowTextStr(hDob);
            if (sDob.empty()) { ShowError(L"DOB cannot be empty."); return 0; }
            if (!ValidateDate(sDob)) { ShowError(L"Invalid Date! Use DD/MM/YYYY."); return 0; }

            // 5. Address
            std::wstring sAddr = GetWindowTextStr(hAddr);
            if (sAddr.empty()) { ShowError(L"Address cannot be empty."); return 0; }

            // 6. Semester
            std::wstring sSem = GetWindowTextStr(hSem);
            if (sSem.empty()) { ShowError(L"Semester required."); return 0; }
            int sem = std::stoi(sSem);
            if (sem < 1 || sem > 8) { ShowError(L"Semester must be 1-8."); return 0; }

            // 7. Subject Count
            std::wstring sCnt = GetWindowTextStr(hSubjCount);
            if (sCnt.empty()) { ShowError(L"Subject count required."); return 0; }
            int cnt = std::stoi(sCnt);
            if (cnt < 1 || cnt > 5) { ShowError(L"Subject count must be 1-5."); return 0; }

            // Store in Temp
            g_tempStudent.id = id;
            g_tempStudent.name = sName;
            g_tempStudent.fatherName = sFName;
            g_tempStudent.dob = sDob;
            g_tempStudent.address = sAddr;
            g_tempStudent.semester = sem;
            g_tempSubjCount = cnt;

            // Close Step 1 and Open Step 2
            DestroyWindow(hwnd);

            WNDCLASS wc = { 0 };
            wc.lpfnWndProc = AddSubjectsProc;
            wc.hInstance = g_hInst;
            wc.lpszClassName = L"AddSubjectsWnd";
            wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
            RegisterClass(&wc);

            CreateWindow(L"AddSubjectsWnd", L"Add Subjects", WS_VISIBLE | WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT, CW_USEDEFAULT, 350, 400, g_hMainWnd, NULL, g_hInst, NULL);
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// --- DISPLAY ALL WINDOW ---
void ShowDisplayWindow(HWND parent) {
    if (g_students.empty()) {
        ShowError(L"No records!");
        return;
    }

    std::wstringstream ss;
    ss << L"===== STUDENT RECORDS =====\r\n\r\n";

    for (const auto& s : g_students) {
        ss << L"ID: " << s.id << L"\r\n";
        ss << L"Name: " << s.name << L"\r\n";
        ss << L"Father: " << s.fatherName << L"\r\n";
        ss << L"DOB: " << s.dob << L"\r\n";
        ss << L"Address: " << s.address << L"\r\n";
        ss << L"Semester: " << s.semester << L"\r\n";
        ss << L"Subjects:\r\n";
        for (const auto& sub : s.subjects) {
            ss << L"  - " << sub.name << L" (Marks: " << sub.marks << L", Teacher: " << sub.teacher << L")\r\n";
        }
        ss << L"-----------------------------------\r\n";
    }

    HWND hPopup = CreateWindow(L"EDIT", ss.str().c_str(),
        WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CW_USEDEFAULT, CW_USEDEFAULT, 500, 600, parent, NULL, g_hInst, NULL);
}

// --- SEARCH FUNCTIONALITY ---
LRESULT CALLBACK SearchProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hComboType, hEditInput, hBtnSearch;

    switch (msg) {
    case WM_CREATE:
        CreateWindow(L"STATIC", L"Search By:", WS_VISIBLE | WS_CHILD, 20, 20, 80, 20, hwnd, NULL, g_hInst, NULL);
        hComboType = CreateWindow(L"COMBOBOX", L"", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            100, 20, 150, 100, hwnd, NULL, g_hInst, NULL);
        SendMessage(hComboType, CB_ADDSTRING, 0, (LPARAM)L"1. By ID");
        SendMessage(hComboType, CB_ADDSTRING, 0, (LPARAM)L"2. By Name");
        SendMessage(hComboType, CB_SETCURSEL, 0, 0); // Default to ID

        CreateWindow(L"STATIC", L"Enter Value:", WS_VISIBLE | WS_CHILD, 20, 60, 80, 20, hwnd, NULL, g_hInst, NULL);
        hEditInput = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER,
            100, 60, 150, 25, hwnd, NULL, g_hInst, NULL);

        hBtnSearch = CreateWindow(L"BUTTON", L"Search", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            100, 100, 100, 30, hwnd, (HMENU)1, g_hInst, NULL);
        break;

    case WM_COMMAND: {
        if (LOWORD(wParam) == 1) { // Search Button
            int type = SendMessage(hComboType, CB_GETCURSEL, 0, 0);
            std::wstring input = GetWindowTextStr(hEditInput);

            if (input.empty()) { ShowError(L"Input cannot be empty!"); return 0; }

            std::vector<Student*> found;

            if (type == 0) { // By ID
                if (!IsNumber(input)) { ShowError(L"ID must be a number!"); return 0; }
                int id = std::stoi(input);
                int idx = FindStudentIndexById(id);
                if (idx != -1) found.push_back(&g_students[idx]);
            }
            else { // By Name
                if (!IsAlphaString(input)) { ShowError(L"Name: Only letters and spaces allowed."); return 0; }
                for (auto& s : g_students) {
                    if (s.name == input) found.push_back(&s);
                }
            }

            if (found.empty()) {
                MessageBox(hwnd, L"Not Found!", L"Search Result", MB_ICONWARNING | MB_OK);
            }
            else {
                std::wstringstream ss;
                for (auto* s : found) {
                    ss << L"ID: " << s->id << L"\r\n"
                        << L"Name: " << s->name << L"\r\n"
                        << L"Father: " << s->fatherName << L"\r\n"
                        << L"DOB: " << s->dob << L"\r\n"
                        << L"Address: " << s->address << L"\r\n"
                        << L"Semester: " << s->semester << L"\r\n\r\n";
                }
                MessageBox(hwnd, ss.str().c_str(), L"Student Found", MB_ICONINFORMATION | MB_OK);
            }
        }
        break;
    }
    case WM_CLOSE: DestroyWindow(hwnd); break;
    default: return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

void PerformSearch(HWND parent) {
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = SearchProc;
    wc.hInstance = g_hInst;
    wc.lpszClassName = L"SearchWnd";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClass(&wc);

    CreateWindow(L"SearchWnd", L"Search Student", WS_VISIBLE | WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 300, 200, parent, NULL, g_hInst, NULL);
}

// --- DELETE FUNCTIONALITY ---
void PerformDelete(HWND parent) {
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
        static HWND hEdit;
        switch (msg) {
        case WM_CREATE:
            CreateWindow(L"STATIC", L"Enter ID to Delete:", WS_VISIBLE | WS_CHILD, 10, 10, 200, 20, hwnd, NULL, g_hInst, NULL);
            hEdit = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, 10, 35, 200, 25, hwnd, NULL, g_hInst, NULL);
            CreateWindow(L"BUTTON", L"Delete", WS_VISIBLE | WS_CHILD, 10, 70, 100, 30, hwnd, (HMENU)1, g_hInst, NULL);
            break;
        case WM_COMMAND: {
            if (LOWORD(wParam) == 1) {
                std::wstring term = GetWindowTextStr(hEdit);
                if (term.empty()) return 0;
                int id = std::stoi(term);
                int idx = FindStudentIndexById(id);
                if (idx == -1) {
                    MessageBox(hwnd, L"Not Found!", L"Error", MB_OK);
                }
                else {
                    g_students.erase(g_students.begin() + idx);
                    MessageBox(hwnd, L"Success! Student deleted.", L"Info", MB_OK);
                    DestroyWindow(hwnd);
                }
            }
            break;
        }
        case WM_CLOSE: DestroyWindow(hwnd); break;
        default: return DefWindowProc(hwnd, msg, wParam, lParam);
        }
        return 0;
        };
    wc.hInstance = g_hInst;
    wc.lpszClassName = L"DeleteWnd";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClass(&wc);

    CreateWindow(L"DeleteWnd", L"Delete Student", WS_VISIBLE | WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 250, 150, parent, NULL, g_hInst, NULL);
}

// --- UPDATE FUNCTIONALITY ---
// --- UPDATE FUNCTIONALITY ---
// --- UPDATE FUNCTIONALITY ---
// --- UPDATE FUNCTIONALITY ---
void PerformUpdate(HWND parent) {
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
        static HWND hIdEdit, hOptCombo, hValEdit, hSubjIdxEdit, hFieldCombo;
        static HWND hLblVal, hLblSubjIdx, hLblField;
        static int currentIdx = -1;

        switch (msg) {
        case WM_CREATE:
            CreateWindow(L"STATIC", L"ID:", WS_VISIBLE | WS_CHILD, 10, 10, 30, 20, hwnd, NULL, g_hInst, NULL);
            hIdEdit = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, 50, 10, 100, 25, hwnd, NULL, g_hInst, NULL);
            CreateWindow(L"BUTTON", L"Find", WS_VISIBLE | WS_CHILD, 160, 10, 60, 25, hwnd, (HMENU)1, g_hInst, NULL);

            CreateWindow(L"STATIC", L"Update Field:", WS_VISIBLE | WS_CHILD, 10, 50, 100, 20, hwnd, NULL, g_hInst, NULL);
            hOptCombo = CreateWindow(L"COMBOBOX", L"", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST, 110, 50, 150, 100, hwnd, (HMENU)3, g_hInst, NULL);
            SendMessage(hOptCombo, CB_ADDSTRING, 0, (LPARAM)L"1. ID");
            SendMessage(hOptCombo, CB_ADDSTRING, 0, (LPARAM)L"2. Name");
            SendMessage(hOptCombo, CB_ADDSTRING, 0, (LPARAM)L"3. Father Name");
            SendMessage(hOptCombo, CB_ADDSTRING, 0, (LPARAM)L"4. DOB");
            SendMessage(hOptCombo, CB_ADDSTRING, 0, (LPARAM)L"5. Semester");
            SendMessage(hOptCombo, CB_ADDSTRING, 0, (LPARAM)L"6. Subject");
            SendMessage(hOptCombo, CB_ADDSTRING, 0, (LPARAM)L"7. Address");
            SendMessage(hOptCombo, CB_SETCURSEL, 0, 0); // Default to ID

            // Subject specific controls (Initially Hidden)
            hLblSubjIdx = CreateWindow(L"STATIC", L"Subj Index (1-5):", WS_CHILD, 10, 90, 120, 20, hwnd, NULL, g_hInst, NULL);
            hSubjIdxEdit = CreateWindow(L"EDIT", L"", WS_CHILD | WS_BORDER | ES_NUMBER, 130, 90, 50, 25, hwnd, NULL, g_hInst, NULL);

            hLblField = CreateWindow(L"STATIC", L"Subj Field:", WS_CHILD, 10, 130, 100, 20, hwnd, NULL, g_hInst, NULL);
            hFieldCombo = CreateWindow(L"COMBOBOX", L"", WS_CHILD | CBS_DROPDOWNLIST, 110, 130, 100, 100, hwnd, (HMENU)4, g_hInst, NULL);
            SendMessage(hFieldCombo, CB_ADDSTRING, 0, (LPARAM)L"Name");
            SendMessage(hFieldCombo, CB_ADDSTRING, 0, (LPARAM)L"Marks");
            SendMessage(hFieldCombo, CB_ADDSTRING, 0, (LPARAM)L"Teacher");
            SendMessage(hFieldCombo, CB_SETCURSEL, 0, 0);

            // Common Value Input
            hLblVal = CreateWindow(L"STATIC", L"New ID:", WS_VISIBLE | WS_CHILD, 10, 170, 100, 20, hwnd, NULL, g_hInst, NULL);
            // Initial creation as Number (for ID)
            hValEdit = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, 110, 170, 150, 25, hwnd, NULL, g_hInst, NULL);

            CreateWindow(L"BUTTON", L"Update", WS_VISIBLE | WS_CHILD, 100, 210, 100, 30, hwnd, (HMENU)2, g_hInst, NULL);
            break;

        case WM_COMMAND: {
            // Handle ComboBox Changes (Main Option or Subject Field)
            if ((LOWORD(wParam) == 3 && HIWORD(wParam) == CBN_SELCHANGE) ||
                (LOWORD(wParam) == 4 && HIWORD(wParam) == CBN_SELCHANGE)) {

                int opt = SendMessage(hOptCombo, CB_GETCURSEL, 0, 0);
                bool isSubj = (opt == 5); // Index 5 is Subject

                // Toggle Subject Controls
                ShowWindow(hLblSubjIdx, isSubj ? SW_SHOW : SW_HIDE);
                ShowWindow(hSubjIdxEdit, isSubj ? SW_SHOW : SW_HIDE);
                ShowWindow(hLblField, isSubj ? SW_SHOW : SW_HIDE);
                ShowWindow(hFieldCombo, isSubj ? SW_SHOW : SW_HIDE);

                // Update Label
                const wchar_t* labels[] = { L"New ID:", L"New Name:", L"New F.Name:", L"New DOB:", L"New Semester:", L"New Value:", L"New Address:" };
                SetWindowText(hLblVal, labels[opt]);

                // Determine if we need Number or Text style
                bool isNumber = false;
                if (opt == 0) isNumber = true; // ID
                else if (opt == 4) isNumber = true; // Semester
                else if (opt == 5) { // Subject
                    int fOpt = SendMessage(hFieldCombo, CB_GETCURSEL, 0, 0);
                    if (fOpt == 1) isNumber = true; // Marks
                }

                // Recreate Edit Control with correct style
                DestroyWindow(hValEdit);
                hValEdit = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | (isNumber ? ES_NUMBER : 0),
                    110, 170, 150, 25, hwnd, NULL, g_hInst, NULL);

                // Set font to default GUI font (optional but looks better)
                SendMessage(hValEdit, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
            }

            if (LOWORD(wParam) == 1) { // Find
                std::wstring sId = GetWindowTextStr(hIdEdit);
                if (sId.empty()) { MessageBox(hwnd, L"Input cannot be empty!", L"Error", MB_OK); return 0; }
                currentIdx = FindStudentIndexById(std::stoi(sId));
                if (currentIdx == -1) MessageBox(hwnd, L"Not Found!", L"Error", MB_OK);
                else MessageBox(hwnd, L"Student Found. Select field to update.", L"Info", MB_OK);
            }

            if (LOWORD(wParam) == 2) { // Update
                if (currentIdx == -1) { MessageBox(hwnd, L"Find student first!", L"Error", MB_OK); return 0; }

                int opt = SendMessage(hOptCombo, CB_GETCURSEL, 0, 0);
                std::wstring val = GetWindowTextStr(hValEdit);

                if (opt == 5) { // Subject Update
                    if (g_students[currentIdx].subjects.empty()) {
                        MessageBox(hwnd, L"No subjects to update!", L"Error", MB_OK); return 0;
                    }

                    std::wstring sIdx = GetWindowTextStr(hSubjIdxEdit);
                    if (sIdx.empty()) { MessageBox(hwnd, L"Enter Subject Index", L"Error", MB_OK); return 0; }
                    int idx = std::stoi(sIdx) - 1;

                    if (idx < 0 || idx >= (int)g_students[currentIdx].subjects.size()) {
                        MessageBox(hwnd, L"Invalid Subject Index", L"Error", MB_OK); return 0;
                    }

                    int fOpt = SendMessage(hFieldCombo, CB_GETCURSEL, 0, 0);
                    if (fOpt == 0) { // Name
                        if (val.empty()) { MessageBox(hwnd, L"Name cannot be empty.", L"Error", MB_OK); return 0; }
                        if (!IsAlphaString(val)) { MessageBox(hwnd, L"Invalid Name: Only letters and spaces allowed.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].subjects[idx].name = val;
                    }
                    else if (fOpt == 1) { // Marks
                        if (val.empty()) { MessageBox(hwnd, L"Marks cannot be empty.", L"Error", MB_OK); return 0; }
                        int m = std::stoi(val);
                        if (m < 0 || m > 100) { MessageBox(hwnd, L"Invalid Marks: Must be 0-100.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].subjects[idx].marks = m;
                    }
                    else if (fOpt == 2) { // Teacher
                        if (val.empty()) { MessageBox(hwnd, L"Teacher Name cannot be empty.", L"Error", MB_OK); return 0; }
                        if (!IsAlphaString(val)) { MessageBox(hwnd, L"Invalid Teacher: Only letters and spaces allowed.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].subjects[idx].teacher = val;
                    }
                }
                else {
                    // Handle other updates
                    if (opt == 0) { // ID
                        if (val.empty()) { MessageBox(hwnd, L"ID cannot be empty.", L"Error", MB_OK); return 0; }
                        // IsNumber check is implicit due to ES_NUMBER but good to keep
                        if (!IsNumber(val)) { MessageBox(hwnd, L"Invalid ID", L"Error", MB_OK); return 0; }
                        int newId = std::stoi(val);
                        for (int i = 0; i < (int)g_students.size(); i++) {
                            if (i != currentIdx && g_students[i].id == newId) {
                                MessageBox(hwnd, L"ID already exists!", L"Error", MB_OK); return 0;
                            }
                        }
                        g_students[currentIdx].id = newId;
                    }
                    else if (opt == 1) { // Name
                        if (val.empty()) { MessageBox(hwnd, L"Name cannot be empty.", L"Error", MB_OK); return 0; }
                        if (!IsAlphaString(val)) { MessageBox(hwnd, L"Invalid Name: Only letters and spaces allowed.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].name = val;
                    }
                    else if (opt == 2) { // Father Name
                        if (val.empty()) { MessageBox(hwnd, L"Father Name cannot be empty.", L"Error", MB_OK); return 0; }
                        if (!IsAlphaString(val)) { MessageBox(hwnd, L"Invalid Father Name: Only letters and spaces allowed.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].fatherName = val;
                    }
                    else if (opt == 3) { // DOB
                        if (val.empty()) { MessageBox(hwnd, L"DOB cannot be empty.", L"Error", MB_OK); return 0; }
                        if (!ValidateDate(val)) { MessageBox(hwnd, L"Invalid DOB! Use DD/MM/YYYY.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].dob = val;
                    }
                    else if (opt == 4) { // Semester
                        if (val.empty()) { MessageBox(hwnd, L"Semester cannot be empty.", L"Error", MB_OK); return 0; }
                        int sem = std::stoi(val);
                        if (sem < 1 || sem > 8) { MessageBox(hwnd, L"Invalid Semester: Must be 1-8.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].semester = sem;
                    }
                    else if (opt == 6) { // Address
                        if (val.empty()) { MessageBox(hwnd, L"Address cannot be empty.", L"Error", MB_OK); return 0; }
                        g_students[currentIdx].address = val;
                    }
                }
                MessageBox(hwnd, L"Success!", L"Info", MB_OK);
            }
            break;
        }
        case WM_CLOSE: DestroyWindow(hwnd); break;
        default: return DefWindowProc(hwnd, msg, wParam, lParam);
        }
        return 0;
        };
    wc.hInstance = g_hInst;
    wc.lpszClassName = L"UpdateWnd";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClass(&wc);

    CreateWindow(L"UpdateWnd", L"Update Student", WS_VISIBLE | WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 350, 300, parent, NULL, g_hInst, NULL);
}

// --- CALCULATE RESULT ---
void PerformResult(HWND parent) {
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
        static HWND hEdit;
        switch (msg) {
        case WM_CREATE:
            CreateWindow(L"STATIC", L"Enter ID for Result:", WS_VISIBLE | WS_CHILD, 10, 10, 200, 20, hwnd, NULL, g_hInst, NULL);
            hEdit = CreateWindow(L"EDIT", L"", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_NUMBER, 10, 35, 200, 25, hwnd, NULL, g_hInst, NULL);
            CreateWindow(L"BUTTON", L"Generate", WS_VISIBLE | WS_CHILD, 10, 70, 100, 30, hwnd, (HMENU)1, g_hInst, NULL);
            break;
        case WM_COMMAND: {
            if (LOWORD(wParam) == 1) {
                std::wstring term = GetWindowTextStr(hEdit);
                if (term.empty()) return 0;
                int id = std::stoi(term);
                int idx = FindStudentIndexById(id);
                if (idx == -1) {
                    MessageBox(hwnd, L"Not Found!", L"Error", MB_OK);
                }
                else {
                    const auto& s = g_students[idx];
                    if (s.subjects.empty()) { MessageBox(hwnd, L"No subjects!", L"Error", MB_OK); return 0; }

                    int total = 0;
                    for (const auto& sub : s.subjects) total += sub.marks;

                    double avg = (double)total / s.subjects.size();
                    double gpa = (avg * 4.0) / 100.0;

                    std::wstringstream ss;
                    ss << L"===== RESULT =====\n";
                    ss << L"Total Marks: " << total << L"\n";
                    ss << L"Average: " << std::fixed << std::setprecision(2) << avg << L"%\n";
                    ss << L"GPA: " << gpa << L"/4.00";

                    MessageBox(hwnd, ss.str().c_str(), L"Result", MB_OK);
                }
            }
            break;
        }
        case WM_CLOSE: DestroyWindow(hwnd); break;
        default: return DefWindowProc(hwnd, msg, wParam, lParam);
        }
        return 0;
        };
    wc.hInstance = g_hInst;
    wc.lpszClassName = L"ResultWnd";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClass(&wc);

    CreateWindow(L"ResultWnd", L"Generate Result", WS_VISIBLE | WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 250, 150, parent, NULL, g_hInst, NULL);
}

// --- TOP PERFORMERS ---
void PerformTopPerformers(HWND parent) {
    if (g_students.empty()) { ShowError(L"No records!"); return; }

    // Calculate averages and sort
    struct StudentAvg {
        int index;
        double avg;
    };
    std::vector<StudentAvg> avgs;

    for (int i = 0; i < (int)g_students.size(); i++) {
        const auto& s = g_students[i];
        if (s.subjects.empty()) {
            avgs.push_back({ i, 0.0 });
            continue;
        }
        int total = 0;
        for (const auto& sub : s.subjects) total += sub.marks;
        avgs.push_back({ i, (double)total / s.subjects.size() });
    }

    // Sort descending
    std::sort(avgs.begin(), avgs.end(), [](const StudentAvg& a, const StudentAvg& b) {
        return a.avg > b.avg;
        });

    std::wstringstream ss;
    ss << L"===== TOP 2 PERFORMERS =====\r\n";
    ss << L"============================================\r\n";

    int count = ((int)avgs.size() < 2) ? (int)avgs.size() : 2;
    for (int i = 0; i < count; i++) {
        const auto& s = g_students[avgs[i].index];
        double avg = avgs[i].avg;

        ss << L"\r\nRank #" << (i + 1) << L"\r\n";
        ss << L"ID: " << s.id << L"\r\n";
        ss << L"Name: " << s.name << L"\r\n";
        ss << L"Father: " << s.fatherName << L"\r\n";
        ss << L"Semester: " << s.semester << L"\r\n";
        ss << L"Average: " << std::fixed << std::setprecision(2) << avg << L"%\r\n";
        ss << L" - Grade: " << GetGrade(avg) << L"\r\n";
    }

    HWND hPopup = CreateWindow(L"EDIT", ss.str().c_str(),
        WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 400, parent, NULL, g_hInst, NULL);
}

// --- EXPORT REPORT ---
void PerformExportReport(HWND parent) {
    if (g_students.empty()) { ShowError(L"No records!"); return; }

    std::wstringstream ss;
    ss << L"===== COMPLETE CLASS REPORT =====\r\n";
    ss << L"============================================\r\n";

    for (const auto& s : g_students) {
        ss << L"\r\n============================================\r\n";
        ss << L"ID: " << s.id << L"\r\n";
        ss << L"Name: " << s.name << L"\r\n";
        ss << L"Father: " << s.fatherName << L"\r\n";
        ss << L"DOB: " << s.dob << L"\r\n";
        ss << L"Address: " << s.address << L"\r\n";
        ss << L"Semester: " << s.semester << L"\r\n";

        if (s.subjects.empty()) {
            ss << L"\r\n(No Subjects)\r\n";
        }
        else {
            ss << L"Subjects:\r\n";
            int total = 0;
            for (const auto& sub : s.subjects) {
                ss << L"  - " << sub.name << L" (Marks: " << sub.marks << L", Teacher: " << sub.teacher << L")\r\n";
                total += sub.marks;
            }
            double avg = (double)total / s.subjects.size();
            ss << L"Total Marks: " << total << L"\r\n";
            ss << L"Average: " << std::fixed << std::setprecision(2) << avg << L"%\r\n";
            ss << L" - Grade: " << GetGrade(avg) << L"\r\n";
        }
    }
    ss << L"============================================\r\n";

    HWND hPopup = CreateWindow(L"EDIT", ss.str().c_str(),
        WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        CW_USEDEFAULT, CW_USEDEFAULT, 500, 600, parent, NULL, g_hInst, NULL);
}

// ============================================================================
// MAIN WINDOW PROCEDURE
// ============================================================================

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        // Create Main Menu Buttons
        int y = 40;
        int w = 200;
        int x = (400 - w) / 2; // Center in 400px window

        CreateWindow(L"STATIC", L"===== STUDENT SYSTEM =====", WS_VISIBLE | WS_CHILD | SS_CENTER, x, 10, w, 20, hwnd, NULL, g_hInst, NULL);

        CreateWindow(L"BUTTON", L"1. Add Student", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_ADD, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"2. Display All", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_DISPLAY, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"3. Search", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_SEARCH, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"4. Update", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_UPDATE, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"5. Delete", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_DELETE, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"6. Generate Result", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_RESULT, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"7. Top Performers", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_TOP, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"8. Export Report", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_EXPORT, g_hInst, NULL); y += 35;
        CreateWindow(L"BUTTON", L"9. Exit", WS_VISIBLE | WS_CHILD, x, y, w, 30, hwnd, (HMENU)ID_BTN_EXIT, g_hInst, NULL);
        break;
    }
    case WM_COMMAND: {
        int wmId = LOWORD(wParam);
        switch (wmId) {
        case ID_BTN_ADD: {
            // Register Add Class if not already
            WNDCLASS wc = { 0 };
            wc.lpfnWndProc = AddStudentProc;
            wc.hInstance = g_hInst;
            wc.lpszClassName = L"AddStudentWnd";
            wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
            RegisterClass(&wc);

            CreateWindow(L"AddStudentWnd", L"Add Student (Step 1)", WS_VISIBLE | WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT, CW_USEDEFAULT, 500, 600, hwnd, NULL, g_hInst, NULL);
            break;
        }
        case ID_BTN_DISPLAY: ShowDisplayWindow(hwnd); break;
        case ID_BTN_SEARCH: PerformSearch(hwnd); break;
        case ID_BTN_UPDATE: PerformUpdate(hwnd); break;
        case ID_BTN_DELETE: PerformDelete(hwnd); break;
        case ID_BTN_RESULT: PerformResult(hwnd); break;
        case ID_BTN_TOP: PerformTopPerformers(hwnd); break;
        case ID_BTN_EXPORT: PerformExportReport(hwnd); break;
        case ID_BTN_EXIT: PostQuitMessage(0); break;
        }
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// ============================================================================
// ENTRY POINT
// ============================================================================

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    g_hInst = hInstance;

    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"MainWnd";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    if (!RegisterClass(&wc)) return -1;

    g_hMainWnd = CreateWindow(L"MainWnd", L"Student Result Management System", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        100, 100, 400, 500, NULL, NULL, hInstance, NULL);

    if (!g_hMainWnd) return -1;

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
