#include "entiny/crash/entiny_crash.h"

#include "core/application.h"
#include "core/file_utilities.h"
#include "core/version.h"
#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"
#include "settings.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/labels.h"
#include "window/window_controller.h"
#include "styles/style_layers.h"

#include <rpl/rpl.h>

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtGui/QClipboard>
#include <QtGui/QGuiApplication>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dbghelp.h>
#include <crtdbg.h>

#include <atomic>
#include <csignal>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#endif // Q_OS_WIN

namespace Entiny::Crash {
namespace {

[[nodiscard]] QString Folder() {
	return cWorkingDir() + u"tdata/entiny_crash/"_q;
}

#ifdef Q_OS_WIN

constexpr auto kPathSize = 1024;
constexpr auto kReportSize = 16 * 1024;
constexpr auto kMaxFrames = 62;
constexpr auto kRestartPause = ULONGLONG(60) * 10'000'000;
constexpr auto kWaitPrevious = DWORD(15'000);
constexpr auto kWaitWriter = DWORD(30'000);
constexpr auto kWaitVariable = L"ENTINY_WAIT_PID";

using MiniDumpWriteDumpType = decltype(&::MiniDumpWriteDump);

struct Context {
	EXCEPTION_POINTERS *exception = nullptr;
	const char *reason = nullptr;
	DWORD threadId = 0;
	void *frames[kMaxFrames] = {};
	int framesCount = 0;
};

wchar_t ReportPath[kPathSize] = {};
wchar_t DumpPath[kPathSize] = {};
wchar_t PendingPath[kPathSize] = {};
wchar_t StampPath[kPathSize] = {};
char Report[kReportSize] = {};
int ReportLength = 0;
MiniDumpWriteDumpType DumpWriter = nullptr;
std::atomic<bool> WriteReport = false;
std::atomic<bool> Restart = false;
std::atomic_flag Crashed = ATOMIC_FLAG_INIT;
LPTOP_LEVEL_EXCEPTION_FILTER PreviousFilter = nullptr;
_crt_signal_t PreviousAbort = SIG_DFL;
_purecall_handler PreviousPureCall = nullptr;
_invalid_parameter_handler PreviousInvalidParameter = nullptr;
bool Installed = false;

void Append(const char *format, ...) {
	const auto left = kReportSize - ReportLength;
	if (left <= 1) {
		return;
	}
	va_list arguments;
	va_start(arguments, format);
	const auto written = _vsnprintf_s(
		Report + ReportLength,
		left,
		_TRUNCATE,
		format,
		arguments);
	va_end(arguments);
	ReportLength += (written < 0) ? (left - 1) : written;
}

void AppendAddress(const void *address) {
	auto module = HMODULE();
	const auto flags = GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
		| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT;
	if (!GetModuleHandleExW(
			flags,
			static_cast<LPCWSTR>(address),
			&module)) {
		Append("%p\r\n", address);
		return;
	}
	wchar_t path[kPathSize] = {};
	GetModuleFileNameW(module, path, kPathSize - 1);
	const auto slash = wcsrchr(path, L'\\');
	char name[kPathSize] = {};
	WideCharToMultiByte(
		CP_UTF8,
		0,
		slash ? (slash + 1) : path,
		-1,
		name,
		kPathSize - 1,
		nullptr,
		nullptr);
	const auto offset = reinterpret_cast<uintptr_t>(address)
		- reinterpret_cast<uintptr_t>(module);
	Append("%s+0x%llx\r\n", name, static_cast<unsigned long long>(offset));
}

void WriteFileData(const wchar_t *path, const void *data, DWORD size) {
	const auto file = CreateFileW(
		path,
		GENERIC_WRITE,
		0,
		nullptr,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return;
	}
	auto written = DWORD();
	WriteFile(file, data, size, &written, nullptr);
	CloseHandle(file);
}

void WriteDump(const Context &context) {
	if (!DumpWriter) {
		return;
	}
	const auto file = CreateFileW(
		DumpPath,
		GENERIC_WRITE,
		0,
		nullptr,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return;
	}
	auto info = MINIDUMP_EXCEPTION_INFORMATION();
	info.ThreadId = context.threadId;
	info.ExceptionPointers = context.exception;
	info.ClientPointers = FALSE;
	DumpWriter(
		GetCurrentProcess(),
		GetCurrentProcessId(),
		file,
		MiniDumpNormal,
		context.exception ? &info : nullptr,
		nullptr,
		nullptr);
	CloseHandle(file);
}

DWORD WINAPI Write(LPVOID parameter) {
	const auto &context = *static_cast<const Context*>(parameter);
	auto time = SYSTEMTIME();
	GetLocalTime(&time);
	Append("entinyGram Desktop %s\r\n", AppVersionStr);
	Append(
		"time: %04d-%02d-%02d %02d:%02d:%02d\r\n",
		int(time.wYear),
		int(time.wMonth),
		int(time.wDay),
		int(time.wHour),
		int(time.wMinute),
		int(time.wSecond));
	Append("reason: %s\r\n", context.reason);
	if (const auto exception = context.exception) {
		const auto record = exception->ExceptionRecord;
		Append("code: 0x%08lx\r\n", record->ExceptionCode);
		Append("address: ");
		AppendAddress(record->ExceptionAddress);
	}
	Append("\r\nstack:\r\n");
	for (auto i = 0; i != context.framesCount; ++i) {
		AppendAddress(context.frames[i]);
	}
	WriteFileData(ReportPath, Report, DWORD(ReportLength));
	WriteDump(context);
	WriteFileData(PendingPath, "", 0);
	return 0;
}

[[nodiscard]] bool RestartedRecently(ULONGLONG now) {
	const auto file = CreateFileW(
		StampPath,
		GENERIC_READ,
		FILE_SHARE_READ,
		nullptr,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return false;
	}
	auto stamp = ULONGLONG();
	auto read = DWORD();
	const auto success = ReadFile(
		file,
		&stamp,
		sizeof(stamp),
		&read,
		nullptr);
	CloseHandle(file);
	return success
		&& (read == sizeof(stamp))
		&& (now >= stamp)
		&& (now - stamp < kRestartPause);
}

void LaunchAgain() {
	auto time = FILETIME();
	GetSystemTimeAsFileTime(&time);
	const auto now = (ULONGLONG(time.dwHighDateTime) << 32)
		| time.dwLowDateTime;
	if (RestartedRecently(now)) {
		return;
	}
	WriteFileData(StampPath, &now, sizeof(now));

	static wchar_t path[kPathSize] = {};
	static wchar_t command[32 * 1024] = {};
	if (!GetModuleFileNameW(nullptr, path, kPathSize - 1)
		|| wcsncpy_s(command, GetCommandLineW(), _TRUNCATE)) {
		return;
	}
	wchar_t pid[32] = {};
	swprintf_s(pid, L"%lu", GetCurrentProcessId());
	SetEnvironmentVariableW(kWaitVariable, pid);

	auto startup = STARTUPINFOW();
	startup.cb = sizeof(startup);
	auto process = PROCESS_INFORMATION();
	if (CreateProcessW(
			path,
			command,
			nullptr,
			nullptr,
			FALSE,
			0,
			nullptr,
			nullptr,
			&startup,
			&process)) {
		CloseHandle(process.hThread);
		CloseHandle(process.hProcess);
	}
}

bool Handle(EXCEPTION_POINTERS *exception, const char *reason) {
	if (Crashed.test_and_set()) {
		return false;
	}
	if (WriteReport) {
		static Context context;
		context.exception = exception;
		context.reason = reason;
		context.threadId = GetCurrentThreadId();
		context.framesCount = CaptureStackBackTrace(
			0,
			kMaxFrames,
			context.frames,
			nullptr);
		// entiny: a separate thread still works after a stack overflow.
		const auto thread = CreateThread(
			nullptr,
			0,
			Write,
			&context,
			0,
			nullptr);
		if (thread) {
			WaitForSingleObject(thread, kWaitWriter);
			CloseHandle(thread);
		}
	}
	if (Restart) {
		LaunchAgain();
	}
	return true;
}

LONG WINAPI OnException(EXCEPTION_POINTERS *exception) {
	// entiny: a filter installed over ours may chain back, so enter only once.
	return (Handle(exception, "unhandled exception") && PreviousFilter)
		? PreviousFilter(exception)
		: EXCEPTION_CONTINUE_SEARCH;
}

void OnAbort(int signum) {
	Handle(nullptr, "abort");
	if (PreviousAbort != SIG_DFL && PreviousAbort != SIG_IGN) {
		PreviousAbort(signum);
	}
	TerminateProcess(GetCurrentProcess(), 3);
}

void OnPureCall() {
	Handle(nullptr, "pure virtual function call");
	if (PreviousPureCall) {
		PreviousPureCall();
	}
	TerminateProcess(GetCurrentProcess(), 3);
}

void OnInvalidParameter(
		const wchar_t *expression,
		const wchar_t *function,
		const wchar_t *file,
		unsigned int line,
		uintptr_t reserved) {
	Handle(nullptr, "invalid runtime parameter");
	if (PreviousInvalidParameter) {
		PreviousInvalidParameter(expression, function, file, line, reserved);
	}
	TerminateProcess(GetCurrentProcess(), 3);
}

void HookAbort() {
	const auto previous = std::signal(SIGABRT, OnAbort);
	if (previous != OnAbort && previous != SIG_ERR) {
		PreviousAbort = previous;
	}
}

void Store(wchar_t (&target)[kPathSize], const QString &path) {
	const auto native = QDir::toNativeSeparators(path).toStdWString();
	wcsncpy_s(target, native.c_str(), _TRUNCATE);
}

void Apply(bool report, bool restart) {
	WriteReport = report;
	Restart = restart;
	const auto needed = report || restart;
	if (needed == Installed) {
		return;
	}
	Installed = needed;
	if (!needed) {
		const auto filter = SetUnhandledExceptionFilter(PreviousFilter);
		if (filter != OnException) {
			SetUnhandledExceptionFilter(filter);
		}
		const auto handler = std::signal(SIGABRT, PreviousAbort);
		if (handler != OnAbort) {
			std::signal(SIGABRT, handler);
		}
		const auto pureCall = _set_purecall_handler(PreviousPureCall);
		if (pureCall != OnPureCall) {
			_set_purecall_handler(pureCall);
		}
		const auto invalid = _set_invalid_parameter_handler(
			PreviousInvalidParameter);
		if (invalid != OnInvalidParameter) {
			_set_invalid_parameter_handler(invalid);
		}
		return;
	}
	const auto folder = Folder();
	QDir().mkpath(folder);
	Store(ReportPath, folder + u"crash.txt"_q);
	Store(DumpPath, folder + u"crash.dmp"_q);
	Store(PendingPath, folder + u"crash.pending"_q);
	Store(StampPath, folder + u"restart.stamp"_q);
	if (!DumpWriter) {
		if (const auto library = LoadLibraryExW(
				L"dbghelp.dll",
				nullptr,
				LOAD_LIBRARY_SEARCH_SYSTEM32)) {
			DumpWriter = reinterpret_cast<MiniDumpWriteDumpType>(
				GetProcAddress(library, "MiniDumpWriteDump"));
		}
	}
	const auto filter = SetUnhandledExceptionFilter(OnException);
	if (filter != OnException) {
		PreviousFilter = filter;
	}
	HookAbort();
	const auto pureCall = _set_purecall_handler(OnPureCall);
	if (pureCall != OnPureCall) {
		PreviousPureCall = pureCall;
	}
	const auto invalid = _set_invalid_parameter_handler(OnInvalidParameter);
	if (invalid != OnInvalidParameter) {
		PreviousInvalidParameter = invalid;
	}
}

#endif // Q_OS_WIN

void ReportBox(not_null<::Ui::GenericBox*> box) {
	const auto report = Folder() + u"crash.txt"_q;
	box->setTitle(tr::lng_entiny_crash_title());
	box->addRow(object_ptr<::Ui::FlatLabel>(
		box,
		tr::lng_entiny_crash_text(),
		st::boxLabel));
	box->addButton(tr::lng_entiny_crash_show(), [=] {
		File::ShowInFolder(report);
	});
	box->addButton(tr::lng_close(), [=] {
		box->closeBox();
	});
	box->addLeftButton(tr::lng_entiny_crash_copy(), [=] {
		auto file = QFile(report);
		if (file.open(QIODevice::ReadOnly)) {
			QGuiApplication::clipboard()->setText(
				QString::fromUtf8(file.readAll()));
			box->showToast(tr::lng_text_copied(tr::now));
		}
	});
}

void ShowBox(not_null<::Window::Controller*> window) {
	QFile::remove(Folder() + u"crash.pending"_q);
	window->show(Box(ReportBox));
}

} // namespace

void WaitPrevious() {
#ifdef Q_OS_WIN
	wchar_t value[32] = {};
	const auto length = GetEnvironmentVariableW(kWaitVariable, value, 32);
	if (!length || length >= 32) {
		return;
	}
	SetEnvironmentVariableW(kWaitVariable, nullptr);
	const auto pid = DWORD(wcstoul(value, nullptr, 10));
	if (const auto process = OpenProcess(SYNCHRONIZE, FALSE, pid)) {
		WaitForSingleObject(process, kWaitPrevious);
		CloseHandle(process);
	}
#endif // Q_OS_WIN
}

void Install() {
#ifdef Q_OS_WIN
	static const auto lifetime = new rpl::lifetime();
	rpl::combine(
		Config::CrashReport.value(),
		Config::CrashRestart.value()
	) | rpl::on_next([](bool report, bool restart) {
		Apply(report, restart);
	}, *lifetime);
#endif // Q_OS_WIN
}

void ShowPending(not_null<::Window::Controller*> window) {
#ifdef Q_OS_WIN
	if (Installed) {
		// entiny: CrashReports::Restart() replaces the SIGABRT handler after Install().
		HookAbort();
	}
#endif // Q_OS_WIN
	if (!Config::CrashReport.current()
		|| !QFile::exists(Folder() + u"crash.pending"_q)) {
		return;
	} else if (!window->locked()) {
		ShowBox(window);
		return;
	}
	Core::App().passcodeLockValue(
	) | rpl::filter([](bool locked) {
		return !locked;
	}) | rpl::take(1) | rpl::on_next([=] {
		crl::on_main(window.get(), [=] {
			ShowBox(window);
		});
	}, window->lifetime());
}

} // namespace Entiny::Crash
