//----------------------------------------------------------------------------------------------------------------------
//	CCoreServices.h			©2003 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#pragma once

#include "SVersionInfo.h"

//----------------------------------------------------------------------------------------------------------------------
// MARK: CCoreServices

class CCoreServices {
	// Methods
	public:
										// Info methods
		static			UInt32			getTotalProcessorCoresCount();
		static			UInt64			getPhysicalMemoryByteCount();

#if defined(TARGET_OS_MACOS) || defined(TARGET_OS_WINDOWS)
		static	const	SVersionInfo&	getSystemVersion();
#endif

#if defined(TARGET_OS_MACOS)
		static	const	SVersionInfo&	getCoreAudioVersion();
		static	const	CString&		getProcessorInfo();
		static			UInt32			getPhysicalMemoryPageSize();
#endif

#if defined(TARGET_OS_MACOS) || defined(TARGET_OS_WINDOWS)
		static	const	CString&		getMachineUUIDString();
#endif

										// Debugger methods
		static			void			stopInDebugger(SInt32 code = 0, OSStringVar(message) = OSSTR(""));

	// Properties
	public:
#if defined(TARGET_OS_WINDOWS)
		static	const	UInt32	mWindows10FirstBuildNumber;
		static	const	UInt32	mWindows11FirstBuildNumber;
#endif
};
