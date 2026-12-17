#include "kaf.h"

#include "KafCore_ModuleObject.h"


#ifdef _WINDOWS

#include <commctrl.h>
#include <wchar.h>

#pragma comment(lib, "comctl32.lib")

// ==========================================================================
// وحدة الواجهة الرسومية للغة كاف
// تعتمد على واجهة ويندوز (Win32) لإنشاء النوافذ والعناصر التفاعلية.
// ==========================================================================

#define GUI_MAX_CONTROLS 512
#define GUI_MAX_EVENTS 256


enum {
	GUI_EVENT_CLICK = 1,
	GUI_EVENT_CHANGE = 2,
	GUI_EVENT_TIMER = 3,
	GUI_EVENT_CLOSE = 4,
};


enum {
	GUI_KIND_BUTTON = 1,
	GUI_KIND_ENTRY,
	GUI_KIND_LABEL,
	GUI_KIND_CHECK,
	GUI_KIND_RADIO,
	GUI_KIND_COMBO,
	GUI_KIND_LIST,
	GUI_KIND_MULTI,
	GUI_KIND_PROGRESS,
};


class GuiControl {
public:
	int id{};
	int kind{};
	HWND handle{};
};


class GuiEvent {
public:
	int type{};
	int id{};
};


static HWND _guiWindow_ = nullptr;
static HINSTANCE _guiInstance_ = nullptr;
static HFONT _guiFont_ = nullptr;
static bool _guiClassRegistered_ = false;
static bool _guiClosed_ = false;
static GuiControl _guiControls_[GUI_MAX_CONTROLS];
static int _guiControlCount_ = 0;
static GuiEvent _guiEvents_[GUI_MAX_EVENTS];
static int _guiEventHead_ = 0;
static int _guiEventTail_ = 0;

// مخازن مؤقتة للتحويل بين نصوص كاف (UTF-8) ونصوص ويندوز (UTF-16)
static wchar_t _guiWideBuffer_[4096];
static char _guiUtf8Buffer_[16384];


static const wchar_t* _guiToWide(const char* _text) {
	_guiWideBuffer_[0] = L'\0';
	if (_text == nullptr) {
		return _guiWideBuffer_;
	}
	int length = MultiByteToWideChar(CP_UTF8, 0, _text, -1, _guiWideBuffer_,
		(int)KAF_ARRAY_LENGTH(_guiWideBuffer_));
	if (length <= 0) {
		_guiWideBuffer_[0] = L'\0';
	}
	return _guiWideBuffer_;
}


static const char* _guiToUtf8(const wchar_t* _text) {
	_guiUtf8Buffer_[0] = '\0';
	if (_text == nullptr) {
		return _guiUtf8Buffer_;
	}
	int length = WideCharToMultiByte(CP_UTF8, 0, _text, -1, _guiUtf8Buffer_,
		(int)KAF_ARRAY_LENGTH(_guiUtf8Buffer_), nullptr, nullptr);
	if (length <= 0) {
		_guiUtf8Buffer_[0] = '\0';
	}
	return _guiUtf8Buffer_;
}


static void _guiPushEvent(int _type, int _id) {
	int next = (_guiEventTail_ + 1) % GUI_MAX_EVENTS;
	if (next == _guiEventHead_) {
		return; // قائمة الأحداث ممتلئة
	}
	_guiEvents_[_guiEventTail_].type = _type;
	_guiEvents_[_guiEventTail_].id = _id;
	_guiEventTail_ = next;
}


static bool _guiPopEvent(GuiEvent* _event) {
	if (_guiEventHead_ == _guiEventTail_) {
		return false;
	}
	*_event = _guiEvents_[_guiEventHead_];
	_guiEventHead_ = (_guiEventHead_ + 1) % GUI_MAX_EVENTS;
	return true;
}


static void _guiClearEvents() {
	_guiEventHead_ = 0;
	_guiEventTail_ = 0;
}


static LRESULT CALLBACK _guiWindowProc(HWND _hwnd, UINT _message,
	WPARAM _wParam, LPARAM _lParam) {
	switch (_message) {
	case WM_COMMAND: {
		int id = LOWORD(_wParam);
		int code = HIWORD(_wParam);
		int kind = 0;
		for (int i = 0; i < _guiControlCount_; i++) {
			if (_guiControls_[i].id == id) {
				kind = _guiControls_[i].kind;
				break;
			}
		}
		if (code == BN_CLICKED) {
			if (kind == GUI_KIND_CHECK or kind == GUI_KIND_RADIO) {
				_guiPushEvent(GUI_EVENT_CHANGE, id);
			}
			else {
				_guiPushEvent(GUI_EVENT_CLICK, id);
			}
		}
		else if (code == CBN_SELCHANGE or code == LBN_SELCHANGE) {
			_guiPushEvent(GUI_EVENT_CHANGE, id);
		}
		return 0;
	}
	case WM_TIMER:
		_guiPushEvent(GUI_EVENT_TIMER, (int)_wParam);
		return 0;
	case WM_CTLCOLORSTATIC: {
		HDC hdc = (HDC)_wParam;
		SetBkMode(hdc, TRANSPARENT);
		return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
	}
	case WM_CLOSE:
		_guiPushEvent(GUI_EVENT_CLOSE, 0);
		_guiClosed_ = true;
		DestroyWindow(_hwnd);
		return 0;
	case WM_DESTROY:
		_guiWindow_ = nullptr;
		_guiControlCount_ = 0;
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(_hwnd, _message, _wParam, _lParam);
}


static HWND _guiFindControl(int _id) {
	for (int i = 0; i < _guiControlCount_; i++) {
		if (_guiControls_[i].id == _id) {
			return _guiControls_[i].handle;
		}
	}
	return nullptr;
}


static int _guiFindControlKind(int _id) {
	for (int i = 0; i < _guiControlCount_; i++) {
		if (_guiControls_[i].id == _id) {
			return _guiControls_[i].kind;
		}
	}
	return 0;
}


static KafObject* _guiAddControl(const wchar_t* _className, const char* _text,
	DWORD _style, int _x, int _y, int _width, int _height, int _kind,
	HWND* _outHandle = nullptr) {
	if (_guiWindow_ == nullptr) {
		kafErr_setString(_kafExcRuntimeError_,
			"يجب إنشاء النافذة أولًا باستخدام انشئ_نافذة()");
		return nullptr;
	}
	if (_guiControlCount_ >= GUI_MAX_CONTROLS) {
		kafErr_setString(_kafExcRuntimeError_, "عدد عناصر الواجهة كبير جدًا");
		return nullptr;
	}
	int id = _guiControlCount_ + 1;
	HWND control = CreateWindowExW(0, _className, _guiToWide(_text),
		WS_CHILD | WS_VISIBLE | _style,
		_x, _y, _width, _height,
		_guiWindow_, (HMENU)(INT_PTR)id, _guiInstance_, nullptr);
	if (control == nullptr) {
		kafErr_setString(_kafExcRuntimeError_, "تعذر إنشاء عنصر في الواجهة");
		return nullptr;
	}
	if (_guiFont_ != nullptr) {
		SendMessageW(control, WM_SETFONT, (WPARAM)_guiFont_, TRUE);
	}
	_guiControls_[_guiControlCount_].id = id;
	_guiControls_[_guiControlCount_].kind = _kind;
	_guiControls_[_guiControlCount_].handle = control;
	_guiControlCount_++;
	if (_outHandle != nullptr) {
		*_outHandle = control;
	}
	return kafLong_fromLong(id);
}


static HWND _guiGetControl(int _id) {
	HWND control = _guiFindControl(_id);
	if (control == nullptr) {
		kafErr_setString(_kafExcValueError_, "معرف العنصر غير صالح");
	}
	return control;
}


static HWND _guiGetCheckControl(int _id) {
	HWND control = _guiGetControl(_id);
	if (control == nullptr) {
		return nullptr;
	}
	int kind = _guiFindControlKind(_id);
	if (kind != GUI_KIND_CHECK and kind != GUI_KIND_RADIO) {
		kafErr_setString(_kafExcValueError_, "العنصر ليس خانة اختيار");
		return nullptr;
	}
	return control;
}


static HWND _guiGetListControl(int _id) {
	HWND control = _guiGetControl(_id);
	if (control == nullptr) {
		return nullptr;
	}
	int kind = _guiFindControlKind(_id);
	if (kind != GUI_KIND_COMBO and kind != GUI_KIND_LIST) {
		kafErr_setString(_kafExcValueError_, "العنصر ليس قائمة");
		return nullptr;
	}
	return control;
}


static HWND _guiGetProgressControl(int _id) {
	HWND control = _guiGetControl(_id);
	if (control == nullptr) {
		return nullptr;
	}
	if (_guiFindControlKind(_id) != GUI_KIND_PROGRESS) {
		kafErr_setString(_kafExcValueError_, "العنصر ليس شريط تقدم");
		return nullptr;
	}
	return control;
}


static KafObject* gui_createWindow(KafObject* _self, KafObject* _args) {
	const char* title = nullptr;
	KafIntT width = 400;
	KafIntT height = 400;

	if (!kafArg_parseTuple(_args, "s|ii:انشئ_نافذة",
		&title, &width, &height)) {
		return nullptr;
	}
	if (_guiWindow_ != nullptr) {
		kafErr_setString(_kafExcRuntimeError_, "تم إنشاء النافذة مسبقًا");
		return nullptr;
	}

	_guiInstance_ = GetModuleHandleW(nullptr);

	INITCOMMONCONTROLSEX icc{};
	icc.dwSize = sizeof(icc);
	icc.dwICC = ICC_PROGRESS_CLASS;
	InitCommonControlsEx(&icc);

	if (!_guiClassRegistered_) {
		WNDCLASSW windowClass{};
		windowClass.lpfnWndProc = _guiWindowProc;
		windowClass.hInstance = _guiInstance_;
		windowClass.lpszClassName = L"KafGuiWindow";
		windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		windowClass.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		if (RegisterClassW(&windowClass) == 0) {
			kafErr_setString(_kafExcRuntimeError_, "تعذر تسجيل صنف النافذة");
			return nullptr;
		}
		_guiClassRegistered_ = true;
	}

	if (_guiFont_ == nullptr) {
		_guiFont_ = CreateFontW(-20, 0, 0, 0, FW_NORMAL,
			FALSE, FALSE, FALSE, DEFAULT_CHARSET,
			OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
			DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
	}

	DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	RECT rect = { 0, 0, width, height };
	AdjustWindowRect(&rect, style, FALSE);

	HWND window = CreateWindowExW(0, L"KafGuiWindow", _guiToWide(title),
		style, CW_USEDEFAULT, CW_USEDEFAULT,
		rect.right - rect.left, rect.bottom - rect.top,
		nullptr, nullptr, _guiInstance_, nullptr);
	if (window == nullptr) {
		kafErr_setString(_kafExcRuntimeError_, "تعذر إنشاء النافذة");
		return nullptr;
	}

	_guiWindow_ = window;
	_guiClosed_ = false;
	_guiControlCount_ = 0;
	_guiClearEvents();

	// إزالة أي رسالة إغلاق قديمة متبقية من نافذة سابقة
	MSG staleMessage{};
	PeekMessageW(&staleMessage, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE);

	ShowWindow(window, SW_SHOW);
	UpdateWindow(window);

	return KAF_NONE;
}


static KafObject* gui_button(KafObject* _self, KafObject* _args) {
	const char* text = nullptr;
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "siiii:زر", &text, &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"BUTTON", text, WS_TABSTOP | BS_PUSHBUTTON,
		x, y, width, height, GUI_KIND_BUTTON);
}


static KafObject* gui_entry(KafObject* _self, KafObject* _args) {
	const char* text = nullptr;
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "siiii:حقل", &text, &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"EDIT", text,
		WS_BORDER | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL,
		x, y, width, height, GUI_KIND_ENTRY);
}


static KafObject* gui_multiEntry(KafObject* _self, KafObject* _args) {
	const char* text = nullptr;
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "siiii:منطقة_نص", &text, &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"EDIT", text,
		WS_BORDER | WS_TABSTOP | WS_VSCROLL | ES_LEFT | ES_MULTILINE |
		ES_AUTOVSCROLL | ES_WANTRETURN,
		x, y, width, height, GUI_KIND_MULTI);
}


static KafObject* gui_label(KafObject* _self, KafObject* _args) {
	const char* text = nullptr;
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "siiii:تسمية", &text, &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"STATIC", text, SS_LEFT,
		x, y, width, height, GUI_KIND_LABEL);
}


static KafObject* gui_check(KafObject* _self, KafObject* _args) {
	const char* text = nullptr;
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "siiii:خانة_اختيار", &text, &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"BUTTON", text, WS_TABSTOP | BS_AUTOCHECKBOX,
		x, y, width, height, GUI_KIND_CHECK);
}


static KafObject* gui_radio(KafObject* _self, KafObject* _args) {
	const char* text = nullptr;
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "siiii:زر_اختيار", &text, &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"BUTTON", text, WS_TABSTOP | BS_AUTORADIOBUTTON,
		x, y, width, height, GUI_KIND_RADIO);
}


static KafObject* gui_combo(KafObject* _self, KafObject* _args) {
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "iiii:قائمة_منسدلة", &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"COMBOBOX", "",
		WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
		x, y, width, height, GUI_KIND_COMBO);
}


static KafObject* gui_list(KafObject* _self, KafObject* _args) {
	KafIntT x{}, y{}, width{}, height{};

	if (!kafArg_parseTuple(_args, "iiii:قائمة", &x, &y, &width, &height)) {
		return nullptr;
	}
	return _guiAddControl(L"LISTBOX", "",
		WS_BORDER | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY,
		x, y, width, height, GUI_KIND_LIST);
}


static KafObject* gui_progress(KafObject* _self, KafObject* _args) {
	KafIntT x{}, y{}, width{}, height{};
	HWND control = nullptr;

	if (!kafArg_parseTuple(_args, "iiii:شريط_تقدم", &x, &y, &width, &height)) {
		return nullptr;
	}
	KafObject* result = _guiAddControl(PROGRESS_CLASSW, "",
		PBS_SMOOTH, x, y, width, height, GUI_KIND_PROGRESS, &control);
	if (result != nullptr and control != nullptr) {
		SendMessageW(control, PBM_SETRANGE32, 0, 100);
		SendMessageW(control, PBM_SETPOS, 0, 0);
	}
	return result;
}


static KafObject* gui_setText(KafObject* _self, KafObject* _args) {
	KafIntT id{};
	const char* text = nullptr;

	if (!kafArg_parseTuple(_args, "is:ضع_نص", &id, &text)) {
		return nullptr;
	}
	HWND control = _guiGetControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	SetWindowTextW(control, _guiToWide(text));
	return KAF_NONE;
}


static KafObject* gui_getText(KafObject* _self, KafObject* _args) {
	KafIntT id{};

	if (!kafArg_parseTuple(_args, "i:اقرا_نص", &id)) {
		return nullptr;
	}
	HWND control = _guiGetControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	wchar_t buffer[4096];
	buffer[0] = L'\0';
	GetWindowTextW(control, buffer, (int)KAF_ARRAY_LENGTH(buffer));
	return kafUStr_fromString(_guiToUtf8(buffer));
}


static KafObject* gui_focus(KafObject* _self, KafObject* _args) {
	KafIntT id{};

	if (!kafArg_parseTuple(_args, "i:اجعل_التركيز", &id)) {
		return nullptr;
	}
	HWND control = _guiGetControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	SetFocus(control);
	return KAF_NONE;
}


static KafObject* gui_setTitle(KafObject* _self, KafObject* _args) {
	const char* title = nullptr;

	if (!kafArg_parseTuple(_args, "s:ضع_عنوان", &title)) {
		return nullptr;
	}
	if (_guiWindow_ == nullptr) {
		kafErr_setString(_kafExcRuntimeError_,
			"يجب إنشاء النافذة أولًا باستخدام انشئ_نافذة()");
		return nullptr;
	}
	SetWindowTextW(_guiWindow_, _guiToWide(title));
	return KAF_NONE;
}


static KafObject* gui_closeWindow(KafObject* _self, KafObject* _args) {
	if (!kafArg_parseTuple(_args, ":اغلق_النافذة")) {
		return nullptr;
	}
	if (_guiWindow_ != nullptr) {
		DestroyWindow(_guiWindow_);
		_guiWindow_ = nullptr;
	}
	_guiClosed_ = true;
	return KAF_NONE;
}


static KafObject* gui_getCheck(KafObject* _self, KafObject* _args) {
	KafIntT id{};

	if (!kafArg_parseTuple(_args, "i:حالة_اختيار", &id)) {
		return nullptr;
	}
	HWND control = _guiGetCheckControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	LRESULT state = SendMessageW(control, BM_GETCHECK, 0, 0);
	return kafLong_fromLong(state == BST_CHECKED ? 1 : 0);
}


static KafObject* gui_setCheck(KafObject* _self, KafObject* _args) {
	KafIntT id{};
	KafIntT value{};

	if (!kafArg_parseTuple(_args, "ii:ضع_حالة", &id, &value)) {
		return nullptr;
	}
	HWND control = _guiGetCheckControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	SendMessageW(control, BM_SETCHECK, value != 0 ? BST_CHECKED : BST_UNCHECKED, 0);
	return KAF_NONE;
}


static KafObject* gui_addItem(KafObject* _self, KafObject* _args) {
	KafIntT id{};
	const char* text = nullptr;

	if (!kafArg_parseTuple(_args, "is:اضف_عنصر", &id, &text)) {
		return nullptr;
	}
	HWND control = _guiGetListControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	int kind = _guiFindControlKind(id);
	LRESULT index = (kind == GUI_KIND_COMBO)
		? SendMessageW(control, CB_ADDSTRING, 0, (LPARAM)_guiToWide(text))
		: SendMessageW(control, LB_ADDSTRING, 0, (LPARAM)_guiToWide(text));
	if (index < 0) {
		kafErr_setString(_kafExcRuntimeError_, "تعذر إضافة العنصر إلى القائمة");
		return nullptr;
	}
	return kafLong_fromLong((long)index);
}


static KafObject* gui_clearItems(KafObject* _self, KafObject* _args) {
	KafIntT id{};

	if (!kafArg_parseTuple(_args, "i:امسح_عناصر", &id)) {
		return nullptr;
	}
	HWND control = _guiGetListControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	if (_guiFindControlKind(id) == GUI_KIND_COMBO) {
		SendMessageW(control, CB_RESETCONTENT, 0, 0);
	}
	else {
		SendMessageW(control, LB_RESETCONTENT, 0, 0);
	}
	return KAF_NONE;
}


static KafObject* gui_getSelection(KafObject* _self, KafObject* _args) {
	KafIntT id{};

	if (!kafArg_parseTuple(_args, "i:احضر_اختيار", &id)) {
		return nullptr;
	}
	HWND control = _guiGetListControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	LRESULT index = (_guiFindControlKind(id) == GUI_KIND_COMBO)
		? SendMessageW(control, CB_GETCURSEL, 0, 0)
		: SendMessageW(control, LB_GETCURSEL, 0, 0);
	return kafLong_fromLong((long)index);
}


static KafObject* gui_setSelection(KafObject* _self, KafObject* _args) {
	KafIntT id{};
	KafIntT index{};

	if (!kafArg_parseTuple(_args, "ii:ضع_اختيار", &id, &index)) {
		return nullptr;
	}
	HWND control = _guiGetListControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	if (_guiFindControlKind(id) == GUI_KIND_COMBO) {
		SendMessageW(control, CB_SETCURSEL, (WPARAM)index, 0);
	}
	else {
		SendMessageW(control, LB_SETCURSEL, (WPARAM)index, 0);
	}
	return KAF_NONE;
}


static KafObject* gui_getItem(KafObject* _self, KafObject* _args) {
	KafIntT id{};
	KafIntT index{};

	if (!kafArg_parseTuple(_args, "ii:اقرا_عنصر", &id, &index)) {
		return nullptr;
	}
	HWND control = _guiGetListControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	wchar_t buffer[4096];
	buffer[0] = L'\0';
	LRESULT length = (_guiFindControlKind(id) == GUI_KIND_COMBO)
		? SendMessageW(control, CB_GETLBTEXT, (WPARAM)index, (LPARAM)buffer)
		: SendMessageW(control, LB_GETTEXT, (WPARAM)index, (LPARAM)buffer);
	if (length < 0) {
		kafErr_setString(_kafExcValueError_, "فهرس العنصر غير صالح");
		return nullptr;
	}
	return kafUStr_fromString(_guiToUtf8(buffer));
}


static KafObject* gui_setProgress(KafObject* _self, KafObject* _args) {
	KafIntT id{};
	KafIntT value{};

	if (!kafArg_parseTuple(_args, "ii:ضع_قيمة_تقدم", &id, &value)) {
		return nullptr;
	}
	HWND control = _guiGetProgressControl(id);
	if (control == nullptr) {
		return nullptr;
	}
	SendMessageW(control, PBM_SETPOS, (WPARAM)value, 0);
	return KAF_NONE;
}


static KafObject* gui_message(KafObject* _self, KafObject* _args) {
	const char* title = nullptr;
	const char* text = nullptr;

	if (!kafArg_parseTuple(_args, "ss:رسالة", &title, &text)) {
		return nullptr;
	}
	wchar_t titleBuffer[4096];
	wcscpy_s(titleBuffer, _guiToWide(title));
	MessageBoxW(nullptr, _guiToWide(text), titleBuffer,
		MB_OK | MB_ICONINFORMATION);
	return KAF_NONE;
}


static KafObject* gui_setTimer(KafObject* _self, KafObject* _args) {
	KafIntT id{};
	KafIntT milliseconds{};

	if (!kafArg_parseTuple(_args, "ii:مؤقت", &id, &milliseconds)) {
		return nullptr;
	}
	if (_guiGetControl(id) == nullptr) {
		return nullptr;
	}
	if (milliseconds <= 0) {
		kafErr_setString(_kafExcValueError_, "المدة يجب أن تكون أكبر من صفر");
		return nullptr;
	}
	UINT_PTR timer = SetTimer(_guiWindow_, (UINT_PTR)id, (UINT)milliseconds, nullptr);
	if (timer == 0) {
		kafErr_setString(_kafExcRuntimeError_, "تعذر إنشاء المؤقت");
		return nullptr;
	}
	return kafLong_fromLong((long)timer);
}


static KafObject* gui_killTimer(KafObject* _self, KafObject* _args) {
	KafIntT id{};

	if (!kafArg_parseTuple(_args, "i:الغ_مؤقت", &id)) {
		return nullptr;
	}
	if (_guiWindow_ != nullptr) {
		KillTimer(_guiWindow_, (UINT_PTR)id);
	}
	return KAF_NONE;
}


static KafObject* gui_nextEvent(KafObject* _self, KafObject* _args) {
	if (!kafArg_parseTuple(_args, ":التقط_حدث")) {
		return nullptr;
	}
	if (_guiWindow_ == nullptr and !_guiClosed_) {
		kafErr_setString(_kafExcRuntimeError_,
			"يجب إنشاء النافذة أولًا باستخدام انشئ_نافذة()");
		return nullptr;
	}

	GuiEvent event{};
	if (!_guiPopEvent(&event)) {
		MSG message{};
		while (true) {
			while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
				TranslateMessage(&message);
				DispatchMessageW(&message);
			}
			if (_guiPopEvent(&event)) {
				break;
			}
			if (_guiClosed_) {
				event.type = GUI_EVENT_CLOSE;
				event.id = 0;
				break;
			}
			// انتظار قصير لتجنب استهلاك المعالج بالكامل
			KAF_BEGIN_ALLOW_THREADS
			Sleep(10);
			KAF_END_ALLOW_THREADS
		}
	}
	if (event.type == 0) {
		event.type = GUI_EVENT_CLOSE;
		event.id = 0;
	}

	const char* name = "اغلاق";
	if (event.type == GUI_EVENT_CLICK) {
		name = "زر";
	}
	else if (event.type == GUI_EVENT_CHANGE) {
		name = "اختيار";
	}
	else if (event.type == GUI_EVENT_TIMER) {
		name = "مؤقت";
	}

	KafObject* nameObject = kafUStr_fromString(name);
	if (nameObject == nullptr) {
		return nullptr;
	}
	KafObject* idObject = kafLong_fromLong(event.id);
	if (idObject == nullptr) {
		KAF_DECREF(nameObject);
		return nullptr;
	}
	KafObject* result = kafTuple_new(2);
	if (result == nullptr) {
		KAF_DECREF(nameObject);
		KAF_DECREF(idObject);
		return nullptr;
	}
	KAFTUPLE_SET_ITEM(result, 0, nameObject);
	KAFTUPLE_SET_ITEM(result, 1, idObject);
	return result;
}


#else // !_WINDOWS

static KafObject* gui_notSupported(KafObject* _self, KafObject* _args) {
	kafErr_setString(_kafExcRuntimeError_,
		"وحدة الواجهة الرسومية متاحة على نظام ويندوز فقط حاليًا");
	return nullptr;
}

#endif // _WINDOWS


#ifdef _WINDOWS
#define GUI_METHOD(_name, _func) {_name, _func, METHOD_VARARGS}
#else
#define GUI_METHOD(_name, _func) {_name, gui_notSupported, METHOD_VARARGS}
#endif

static KafMethodDef _guiMethods_[] = {
	GUI_METHOD("انشئ_نافذة", gui_createWindow),
	GUI_METHOD("زر", gui_button),
	GUI_METHOD("حقل", gui_entry),
	GUI_METHOD("منطقة_نص", gui_multiEntry),
	GUI_METHOD("تسمية", gui_label),
	GUI_METHOD("خانة_اختيار", gui_check),
	GUI_METHOD("زر_اختيار", gui_radio),
	GUI_METHOD("قائمة_منسدلة", gui_combo),
	GUI_METHOD("قائمة", gui_list),
	GUI_METHOD("شريط_تقدم", gui_progress),
	GUI_METHOD("ضع_نص", gui_setText),
	GUI_METHOD("اقرا_نص", gui_getText),
	GUI_METHOD("اجعل_التركيز", gui_focus),
	GUI_METHOD("ضع_عنوان", gui_setTitle),
	GUI_METHOD("اغلق_النافذة", gui_closeWindow),
	GUI_METHOD("حالة_اختيار", gui_getCheck),
	GUI_METHOD("ضع_حالة", gui_setCheck),
	GUI_METHOD("اضف_عنصر", gui_addItem),
	GUI_METHOD("امسح_عناصر", gui_clearItems),
	GUI_METHOD("احضر_اختيار", gui_getSelection),
	GUI_METHOD("ضع_اختيار", gui_setSelection),
	GUI_METHOD("اقرا_عنصر", gui_getItem),
	GUI_METHOD("ضع_قيمة_تقدم", gui_setProgress),
	GUI_METHOD("رسالة", gui_message),
	GUI_METHOD("مؤقت", gui_setTimer),
	GUI_METHOD("الغ_مؤقت", gui_killTimer),
	GUI_METHOD("التقط_حدث", gui_nextEvent),
	{nullptr, nullptr} /* sentinel */
};

#undef GUI_METHOD


static KafModuleDefSlot _guiSlots_[] = {
	{KAF_MOD_MULTIPLE_INTERPRETERS, KAF_MOD_MULTIPLE_INTERPRETERS_NOT_SUPPORTED},
	{KAF_MOD_GIL, KAF_MOD_GIL_USED},
	{0, nullptr}
};


static KafModuleDef _guiModule_ = {
	.base = KAFMODULEDEF_HEAD_INIT,
	.name = "الواجهة",
	.methods = _guiMethods_,
	.slots = _guiSlots_,
};


KAFMODINIT_FUNC kafInit_gui(void) {
	return kafModuleDef_init(&_guiModule_);
}
