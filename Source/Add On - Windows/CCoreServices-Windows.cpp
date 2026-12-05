//----------------------------------------------------------------------------------------------------------------------
//	CCoreServices-Windows.cpp			©2020 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include "CCoreServices.h"

#include "SError.h"

#ifdef __cplusplus_winrt
	// C++/CX
	#include "CPlatform.h"

	using namespace Platform;
	using namespace Windows::ApplicationModel;
#else
	// C++/WinRT
	#include <winrt/Windows.System.Diagnostics.h>
	#include <winrt/Windows.System.Profile.h>

	using namespace winrt::Windows::System::Diagnostics;
#endif

#undef Delete
#include <Windows.h>
#define Delete(x)	{ delete x; x = nil; }

#pragma comment(lib, "advapi32")

//----------------------------------------------------------------------------------------------------------------------
// MARK: Local proc declarations

#ifdef __cplusplus_winrt
	// C++/CX
	static	UInt32	sCountSetBits(ULONG_PTR bits);
#endif

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: CCoreServices

// MARK: Properties

const	UInt32	CCoreServices::mWindows10FirstBuildNumber = 10240;
const	UInt32	CCoreServices::mWindows11FirstBuildNumber = 22000;

// MARK: Methods

//----------------------------------------------------------------------------------------------------------------------
UInt32 CCoreServices::getTotalProcessorCoresCount()
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	static	UInt32	sTotalProcessorCoresCount = 0;
	if (sTotalProcessorCoresCount == 0) {
		// Get sytem info
		SYSTEM_INFO	systemInfo;
		::GetSystemInfo(&systemInfo);

		// Store info
		sTotalProcessorCoresCount = systemInfo.dwNumberOfProcessors;
	}


	return sTotalProcessorCoresCount;
}

//----------------------------------------------------------------------------------------------------------------------
UInt64 CCoreServices::getPhysicalMemoryByteCount()
//----------------------------------------------------------------------------------------------------------------------
{
	static	int64_t	sPhysicalMemoryByteCount = 0;

	if (sPhysicalMemoryByteCount == 0)
		// Get info
#ifdef __cplusplus_winrt
		(void) sPhysicalMemoryByteCount;
#else
		sPhysicalMemoryByteCount =
				SystemDiagnosticInfo::GetForCurrentSystem().MemoryUsage().GetReport().TotalPhysicalSizeInBytes();
#endif

	return sPhysicalMemoryByteCount;
}

//----------------------------------------------------------------------------------------------------------------------
const SVersionInfo& CCoreServices::getSystemVersion()
//----------------------------------------------------------------------------------------------------------------------
{
	static	SVersionInfo*	sVersionInfo = nil;

	if (sVersionInfo == nil) {
		// Get info - major, minor, build number and revision, 16 bits each
#ifdef __cplusplus_winrt
		// C++/CX
		UInt64	deviceFamilyVersion =
						::wcstoull(Windows::System::Profile::AnalyticsInfo::VersionInfo->DeviceFamilyVersion->Data(), NULL,
								10);
#else
		// C++/WinRT
		UInt64	deviceFamilyVersion =
						::wcstoull(
								winrt::Windows::System::Profile::AnalyticsInfo::VersionInfo().DeviceFamilyVersion()
										.c_str(),
								NULL, 10);
#endif

		sVersionInfo =
				new SVersionInfo(CString(OSSTR("Windows")), (UInt8) ((deviceFamilyVersion >> 48) & 0xFFFF),
						(UInt8) ((deviceFamilyVersion >> 32) & 0xFFFF), 0,
						(UInt32) ((deviceFamilyVersion >> 16) & 0xFFFF));
	}

	return *sVersionInfo;
}

//----------------------------------------------------------------------------------------------------------------------
const CString& CCoreServices::getMachineUUIDString()
//----------------------------------------------------------------------------------------------------------------------
{
	static	CString*	sMachineUUIDString = nil;

	if (sMachineUUIDString == nil) {
		// Get info (64-bit registry view so 32-bit builds see the same value)
		TCHAR	buffer[64];
		DWORD	byteCount = sizeof(buffer);
		::RegGetValue(HKEY_LOCAL_MACHINE, TEXT("SOFTWARE\\Microsoft\\Cryptography"), TEXT("MachineGuid"),
				RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, NULL, buffer, &byteCount);

		sMachineUUIDString = new CString(buffer);
	}

	return *sMachineUUIDString;
}

//----------------------------------------------------------------------------------------------------------------------
void CCoreServices::stopInDebugger(SInt32 code, OSStringVar(message))
//----------------------------------------------------------------------------------------------------------------------
{
#ifdef __cplusplus_winrt
	// C++/CX
	throw Platform::Exception::CreateException(code, ref new String(message));
#else
	// C++/WinRT
	_ASSERT_EXPR(true, message);
#endif
}

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - Local proc definitions

#ifdef __cplusplus_winrt
// C++/CX
//----------------------------------------------------------------------------------------------------------------------
UInt32 sCountSetBits(ULONG_PTR bits)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	DWORD		bitCount = sizeof(ULONG_PTR) * 8 - 1;
	UInt32		bitsSetCount = 0;
	ULONG_PTR	bitTest = (ULONG_PTR) 1 << bitCount;

	// Iterate bits
	for (DWORD i = 0; i <= bitCount; i++) {
		// Check
		bitsSetCount += (bits & bitTest) ? 1 : 0;
		bitTest >>= 1;
	}

	return bitsSetCount;
}
#endif
