//----------------------------------------------------------------------------------------------------------------------
//	CFolder-Windows-Win32.cpp			©2020 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include "shlobj.h"

#include "CFolder.h"

#include "CLogServices.h"
#include "SError-Windows.h"

#pragma comment(lib, "shell32")

//----------------------------------------------------------------------------------------------------------------------
// MARK: Macros

#define	CFolderReportErrorAndReturnError(error, message)														\
				{																								\
					CLogServices::logError(error, message,														\
							CString(__FILE__, sizeof(__FILE__), CString::kEncodingUTF8),						\
							CString(__func__, sizeof(__func__), CString::kEncodingUTF8), __LINE__);				\
					CLogServices::logError(																		\
							CString::mSpaceX4 + CString(OSSTR("Folder: ")) + getFilesystemPath().getString());	\
																												\
					return OV<SError>(error);																	\
				}

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - Local procs

//----------------------------------------------------------------------------------------------------------------------
static DWORD sRemoveFolder(const CFilesystemPath& filesystemPath)
//----------------------------------------------------------------------------------------------------------------------
{
	// Find the folder's entries
	WIN32_FIND_DATA	findData;
	HANDLE			findHandle =
							::FindFirstFileEx(
									filesystemPath.appendingComponent(CString(OSSTR("*"))).getString().getOSString(),
									FindExInfoBasic, &findData, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
	if (findHandle == INVALID_HANDLE_VALUE)
		// Error
		return ::GetLastError();

	// Remove each entry
	DWORD	errorCode = ERROR_SUCCESS;
	do {
		// Setup
		CString	name(findData.cFileName);

		// Check entry
		if ((name == CString(OSSTR("."))) || (name == CString(OSSTR(".."))))
			// The folder itself or its parent
			continue;
		else if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
			// File
			if (!::DeleteFile(filesystemPath.appendingComponent(name).getString().getOSString()))
				// Error
				errorCode = ::GetLastError();
		} else if (findData.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
			// Junction or folder link, removed without entering it
			if (!::RemoveDirectory(filesystemPath.appendingComponent(name).getString().getOSString()))
				// Error
				errorCode = ::GetLastError();
		} else
			// Folder
			errorCode = sRemoveFolder(filesystemPath.appendingComponent(name));
	} while ((errorCode == ERROR_SUCCESS) && ::FindNextFile(findHandle, &findData));

	// Check how the search ended
	if ((errorCode == ERROR_SUCCESS) && (::GetLastError() != ERROR_NO_MORE_FILES))
		// Error
		errorCode = ::GetLastError();

	// Cleanup
	::FindClose(findHandle);

	// Remove the folder
	if ((errorCode == ERROR_SUCCESS) && !::RemoveDirectory(filesystemPath.getString().getOSString()))
		// Error
		errorCode = ::GetLastError();

	return errorCode;
}

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CFolder

// MARK: Instance methods

//----------------------------------------------------------------------------------------------------------------------
OV<SError> CFolder::rename(const CString& string)
//----------------------------------------------------------------------------------------------------------------------
{
	// Compose new filesystem path
	CFilesystemPath	filesystemPath = getFilesystemPath().deletingLastComponent().appendingComponent(string);

    // Rename
    if (!::MoveFile(getFilesystemPath().getString().getOSString(), filesystemPath.getString().getOSString()))
		// Failed to rename
		CFolderReportErrorAndReturnError(SErrorFromWindowsError(::GetLastError()),
				CString(OSSTR("Failed to rename folder")));

    // Update
    update(filesystemPath);

    return OV<SError>();
}

//----------------------------------------------------------------------------------------------------------------------
OV<SError> CFolder::create(bool createIntermediateFolders) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Check if exists
	if (doesExist())
		// Exists
		return OV<SError>();

	// Check if creating intermediate folders
	if (createIntermediateFolders) {
		// Create parent
		OV<SError>	error = getParentFolder().create(true);
		ReturnErrorIfError(error);
	}

	// Create
	if (!::CreateDirectory(getFilesystemPath().getString().getOSString(), NULL))
		// Error
		CFolderReportErrorAndReturnError(SErrorFromWindowsError(::GetLastError()),
				CString(OSSTR("Failed to create folder")));

	return OV<SError>();
}

//----------------------------------------------------------------------------------------------------------------------
OV<SError> CFolder::remove() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Remove the folder and everything in it
	DWORD	errorCode = sRemoveFolder(getFilesystemPath());
	if ((errorCode != ERROR_SUCCESS) && (errorCode != ERROR_FILE_NOT_FOUND) && (errorCode != ERROR_PATH_NOT_FOUND))
		// Error
		CFolderReportErrorAndReturnError(SErrorFromWindowsError(errorCode), CString(OSSTR("Failed to remove folder")));

	return OV<SError>();
}

//----------------------------------------------------------------------------------------------------------------------
bool CFolder::doesExist() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Get attributes
	DWORD	attributes = ::GetFileAttributes(getFilesystemPath().getString().getOSString());
	if (attributes == INVALID_FILE_ATTRIBUTES)
		// Not found
		return false;

	return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

// MARK: Class methods

//----------------------------------------------------------------------------------------------------------------------
const CFolder& CFolder::temp()
//----------------------------------------------------------------------------------------------------------------------
{
	static	CFolder*	sFolder = nil;

	if (sFolder == nil) {
		// Setup
		WCHAR	path[MAX_PATH + 1];
		DWORD	length = ::GetTempPathW(MAX_PATH + 1, path);
		if (length > 0) {
			// Success
			path[length - 1] = 0;	// Remove trailing path separator
			sFolder = new CFolder(CFilesystemPath(CString(path)));
		} else
			// Error
			CLogServices::logError(
					CString(OSSTR("GetTempPathW() returned ")) +
							SErrorFromWindowsGetLastError().getInternalDescription());
	}

	return *sFolder;
}

#if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP)
//----------------------------------------------------------------------------------------------------------------------
const CFolder& CFolder::userDesktop()
//----------------------------------------------------------------------------------------------------------------------
{
	static	CFolder*	sFolder = nil;

	if (sFolder == nil) {
		// Setup
		PWSTR	path = NULL;
		auto	result = ::SHGetKnownFolderPath(FOLDERID_Desktop, KF_FLAG_CREATE, NULL, &path);
		if (SUCCEEDED(result)) {
			// Success
			sFolder = new CFolder(CFilesystemPath(CString(path)));
			::CoTaskMemFree(path);
		} else
			// Error
			LogFailedHRESULT(result, OSSTR("SHGetKnownFolderPath for FOLDERID_LocalAppData"));
	}

	return *sFolder;
}

//----------------------------------------------------------------------------------------------------------------------
const CFolder& CFolder::userDocuments()
//----------------------------------------------------------------------------------------------------------------------
{
	static	CFolder*	sFolder = nil;

	if (sFolder == nil) {
		// Setup
		PWSTR	path = NULL;
		auto	result = ::SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_CREATE, NULL, &path);
		if (SUCCEEDED(result)) {
			// Success
			sFolder = new CFolder(CFilesystemPath(CString(path)));
			::CoTaskMemFree(path);
		} else
			// Error
			LogFailedHRESULT(result, OSSTR("SHGetKnownFolderPath for FOLDERID_Documents"));
	}

	return *sFolder;
}

//----------------------------------------------------------------------------------------------------------------------
const CFolder& CFolder::localApplicationData()
//----------------------------------------------------------------------------------------------------------------------
{
	static	CFolder*	sFolder = nil;

	if (sFolder == nil) {
		// Setup
		PWSTR	path = NULL;
		auto	result = ::SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, NULL, &path);
		if (SUCCEEDED(result)) {
			// Success
			sFolder = new CFolder(CFilesystemPath(CString(path)));
			::CoTaskMemFree(path);
		} else
			// Error
			LogFailedHRESULT(result, OSSTR("SHGetKnownFolderPath for FOLDERID_LocalAppData"));
	}

	return *sFolder;
}

//----------------------------------------------------------------------------------------------------------------------
const CFolder& CFolder::programData()
//----------------------------------------------------------------------------------------------------------------------
{
	static	CFolder*	sFolder = nil;

	if (sFolder == nil) {
		// Setup
		PWSTR	path = NULL;
		auto	result = ::SHGetKnownFolderPath(FOLDERID_ProgramData, KF_FLAG_CREATE, NULL, &path);
		if (SUCCEEDED(result)) {
			// Success
			sFolder = new CFolder(CFilesystemPath(CString(path)));
			::CoTaskMemFree(path);
		} else
			// Error
			LogFailedHRESULT(result, OSSTR("SHGetKnownFolderPath for FOLDERID_ProgramData"));
	}

	return *sFolder;
}
#endif
