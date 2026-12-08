//..............................................................................
//
//  This file is part of the AXL library.
//
//  AXL is distributed under the MIT license.
//  For details see accompanying license.txt file,
//  the public copy of which is also available at:
//  http://tibbo.com/downloads/archive/axl/license.txt
//
//..............................................................................

#include "pch.h"
#include "axl_io_FilePathUtils.h"
#include "axl_err_Error.h"

#if (_AXL_OS_WIN)
#	include "axl_io_File.h"
#	include "axl_sys_win_NtDll.h"
#	include "axl_sys_win_NtStatus.h"
#endif

//..............................................................................

#if (_AXL_OS_DARWIN)
char*
get_current_dir_name() {
	size_t size = 128;

	for (;;) {
		char* buffer = (char*)::malloc(size);
		char* result = ::getcwd(buffer, size);
		if (result == buffer)
			return buffer;

		::free(buffer);

		if (errno != ERANGE)
			return NULL;

		size *= 2;
	}
}
#endif

namespace axl {
namespace io {

//..............................................................................

#if (_AXL_OS_WIN)
bool
getTempDir_w(sl::String_w* dir) {
	wchar_t buffer_w[MAX_PATH + 1];
	dword_t length = ::GetTempPathW(countof(buffer_w), buffer_w);
	if (!length)
		return err::failWithLastSystemError();

	return dir->copy(buffer_w, length) != -1;
}
#endif

bool
getTempDir(sl::String* dir) {
#if (_AXL_OS_WIN)
	char buffer[256];
	sl::String_w dir_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	bool result = getTempDir_w(&dir_w);
	if (!result)
		return false;

	return dir->copy(dir_w) != -1;
#else
	const char* tmpDir = ::getenv("TMPDIR");
	return dir->copy(tmpDir && *tmpDir ? tmpDir : "/tmp") != -1;
#endif
}

bool
getHomeDir(sl::String* dir) {
#if (_AXL_OS_WIN)
	wchar_t buffer_w[MAX_PATH + 1];
	HRESULT result = ::SHGetFolderPathW(NULL, CSIDL_PROFILE, NULL, 0, buffer_w);
	if (!SUCCEEDED(result))
		return err::fail((uint_t)result);

	return dir->copy(buffer_w) != -1;
#else
	const char* homeDir = ::getenv("HOME");
	if (homeDir && *homeDir)
		return dir->copy(homeDir) != -1;

	struct passwd* pw = ::getpwuid(::getuid());
	if (!pw)
		return err::failWithLastSystemError();

	return dir->copy(pw->pw_dir) != -1;
#endif
}

bool
createTempFile(
	sl::String* fileName,
	const sl::StringRef& dir,
	const sl::StringRef& prefix
) {
#if (_AXL_OS_WIN)
	char buffer[256];
	sl::String_w dir_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	if (!dir.isEmpty())
		dir_w = dir;
	else if (!getTempDir_w(&dir_w))
		return false;

	wchar_t buffer_w[MAX_PATH + 1];
	uint_t result = ::GetTempFileNameW(dir_w, prefix.s2().szn(), 0, buffer_w);
	if (!result)
		return err::failWithLastSystemError();

	return fileName->copy(buffer_w) != -1;
#else
	if (!dir.isEmpty())
		*fileName = dir;
	else if (!getTempDir(fileName))
		return false;

	if (!fileName->isSuffix('/'))
		fileName->appendCu('/');

	if (!prefix.isEmpty()) {
		fileName->append(prefix);
		fileName->append("XXXXXX");
	} else {
		fileName->append("tmpXXXXXX");
	}

	int fd = ::mkstemp(fileName->p());
	if (fd == -1) {
		err::setLastSystemError();
		fileName->clear();
		return false;
	}

	::close(fd);
	return true;
#endif
}

bool
getCurrentDir(sl::String* dir) {
#if (_AXL_OS_WIN)
	wchar_t buffer_w[1024];
	dword_t length = ::GetCurrentDirectoryW(countof(buffer_w), buffer_w);
	if (!length)
		return err::failWithLastSystemError();

	if (length >= countof(buffer_w))
		return err::fail(err::SystemErrorCode_BufferTooSmall);

	return dir->copy(buffer_w, length) != -1;
#elif (_AXL_OS_POSIX)
	char* p = ::get_current_dir_name();
	if (!p)
		return err::failWithLastSystemError();

	size_t result = dir->copy(p);
	::free(p);
	return result != -1;
#endif
}

bool
setCurrentDir(const sl::StringRef& dir) {
#if (_AXL_OS_WIN)
	bool_t result = ::SetCurrentDirectoryW(dir.s2().sz());
	return err::complete(result);
#elif (_AXL_OS_POSIX)
	int result = ::chdir(dir.sz());
	return err::complete(result == 0);
#endif
}

bool
getExeFilePath(sl::String* filePath) {
#if (_AXL_OS_WIN)
	wchar_t buffer_w[1024];
	dword_t length = ::GetModuleFileNameW(::GetModuleHandle(NULL), buffer_w, countof(buffer_w));
	if (!length || length >= countof(buffer_w))
		return err::failWithLastSystemError();

	return filePath->copy(buffer_w, length) != -1;
#elif (_AXL_OS_LINUX)
	return getSymbolicLinkTarget(filePath, "/proc/self/exe");
#elif (_AXL_OS_DARWIN)
	uint32_t size = 0;
	_NSGetExecutablePath(NULL, &size);

	char buffer[256];
	sl::Array<char> path(mem::StorageKind_Transient, buffer, sizeof(buffer));
	bool result = path.setCount(size);
	if (!result)
		return false;

	_NSGetExecutablePath(path.p(), &size);
	return getFullFilePath(filePath, path.cp());
#else
#	error unsupported OS
#endif
}

bool
getExeDir(sl::String* dir) {
	sl::String filePath;
	return
		getExeFilePath(&filePath) &&
		getDir(dir, filePath);
}

bool
doesFileExist(const sl::StringRef& fileName) {
#if (_AXL_OS_WIN)
	char buffer[256];
	sl::String_w fileName_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	fileName_w = fileName;
	dword_t attributes = ::GetFileAttributesW(fileName_w);
	return attributes != INVALID_FILE_ATTRIBUTES;
#elif (_AXL_OS_POSIX)
	return ::access(fileName.sz(), F_OK) != -1;
#endif
}

#if (_AXL_OS_WIN)
bool
isDir(const sl::StringRef_w& fileName) {
	dword_t attributes = ::GetFileAttributesW(fileName.sz());
	return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

bool
isDir(const sl::StringRef& fileName) {
	char buffer[256];
	sl::String_w fileName_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	fileName_w = fileName;
	return isDir(fileName_w);
}

bool
ensureDirExists(const sl::StringRef& fileName) {
	char buffer[256] = { 0 };
	sl::String_w fileName_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	fileName_w = fileName;

	if (fileName_w.isEmpty() || isDir(fileName_w))
		return true;

	wchar_t* p = fileName_w.getBuffer();
	if (p[1] == ':')
		p += 2;

	while (*p == '\\' || *p == '/') // skip root
		p++;

	while (*p) {
		wchar_t* p2 = p + 1;
		while (*p2 && *p2 != '\\' && *p2 != '/')
			p2++;

		wchar_t c = *p2; // save
		*(wchar_t*)p2 = 0;

		if (!isDir(fileName_w)) {
			bool_t result = ::CreateDirectoryW(fileName_w, NULL);
			if (!result)
				return err::failWithLastSystemError();
		}

		if (!c)
			break;

		*p2 = c; // restore

		p = p2 + 1;
		while (*p == '\\' || *p == '/') // skip separators
			p++;
	}

	return true;
}

#elif (_AXL_OS_POSIX)

bool
isDir(const sl::StringRef& fileName) {
	struct stat st;

	int result = ::stat(fileName.sz(), &st);
	return result == 0 && S_ISDIR(st.st_mode);
}

bool
ensureDirExists(const sl::StringRef& fileName0) {
	if (fileName0.isEmpty() || isDir(fileName0))
		return true;

	sl::String fileName = fileName0;

	char* p = fileName.getBuffer(); // ensure exclusive buffer (we're going to modify it)
	while (*p == '/') // skip root
		p++;

	while (*p) {
		char* p2 = p + 1;
		while (*p2 && *p2 != '/')
			p2++;

		char c = *p2; // save
		*p2 = 0;

		if (!isDir(fileName)) {
			int result = ::mkdir(fileName, S_IRWXU);
			if (result != 0)
				return err::failWithLastSystemError();
		}

		if (!c)
			break;

		*p2 = c; // restore

		p = p2 + 1;
		while (*p == '/') // skip separators
			p++;
	}

	return true;
}

#endif

bool
getFullFilePath(
	sl::String* filePath,
	const sl::StringRef& fileName
) {
#if (_AXL_OS_WIN)
	char buffer[2][256];
	sl::String_w fileName_w(mem::StorageKind_Transient, buffer[0], sizeof(buffer[0]));
	sl::String_w filePath_w(mem::StorageKind_Transient, buffer[1], sizeof(buffer[1]));
	fileName_w = fileName;

	size_t bufferLength = ::GetFullPathNameW(fileName_w, 0, NULL, NULL);
	if (!bufferLength)
		return err::failWithLastSystemError();

	for (;;) {
		wchar_t* p = filePath_w.createBuffer(bufferLength);
		if (!p)
			return false;

		size_t actualLength = ::GetFullPathNameW(fileName_w, bufferLength, p, NULL);
		ASSERT(actualLength != bufferLength); // on success, it should be bufferLength - 1

		if (!actualLength)
			return err::failWithLastSystemError();

		if (actualLength <= bufferLength)
			return filePath->copy(p, actualLength) != -1;

		bufferLength = actualLength; // try again with a bigger buffer
	}

#elif (_AXL_OS_POSIX)
	char fullPath[PATH_MAX];
	char* p = ::realpath(fileName.sz(), fullPath);
	if (!p)
		return err::failWithLastSystemError();

	return filePath->copy(p) != -1;
#endif
}

bool
getDir(
	sl::String* dir,
	const sl::StringRef& filePath
) {
#if (_AXL_OS_WIN)
	char buffer[256];
	sl::String_w filePath_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	filePath_w = filePath;

	wchar_t drive_w[4] = { 0 };
	wchar_t dir_w[1024] = { 0 };

	_wsplitpath_s(
		filePath_w,
		drive_w, countof(drive_w) - 1,
		dir_w, countof(dir_w) - 1,
		NULL, 0,
		NULL, 0
	);

	dir->copy(drive_w);
	return dir->append(dir_w) != -1;
#elif (_AXL_OS_POSIX)
	size_t i = filePath.reverseFind('/');
	if (i == -1) {
		dir->clear();
		return true;
	}

	*dir = filePath.getLeftSubString(i + 1);
	return true;
#endif
}

bool
getFileName(
	sl::String* fileName,
	const sl::StringRef& filePath
) {
#if (_AXL_OS_WIN)
	char buffer[256];
	sl::String_w filePath_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	filePath_w = filePath;

	wchar_t name_w[1024] = { 0 };
	wchar_t extension_w[1024] = { 0 };

	_wsplitpath_s(
		filePath_w,
		NULL, 0,
		NULL, 0,
		name_w, countof(name_w) - 1,
		extension_w, countof(extension_w) - 1
	);

	fileName->copy(name_w);
	return fileName->append(extension_w) != -1;
#elif (_AXL_OS_POSIX)
	size_t i = filePath.reverseFind('/');
	if (i == -1) {
		*fileName = filePath;
		return true;
	}

	*fileName = filePath.getSubString(i + 1);
	return true;
#endif
}

bool
getExtension(
	sl::String* extension,
	const sl::StringRef& filePath
) {
	size_t i = filePath.find('.');
	if (i == -1) {
		extension->clear();
		return true;
	}

	*extension = filePath.getSubString(i);
	return true;
}

sl::String
concatFilePath(
	sl::String* filePath,
	const sl::StringRef& fileName
) {
	if (filePath->isEmpty()) {
		*filePath = fileName;
		return *filePath;
	}

	char last = (*filePath)[filePath->getLength() - 1];

#if (_AXL_OS_WIN)
	if (last != '\\' && last != '/')
		filePath->appendCu('\\');
#elif (_AXL_OS_POSIX)
	if (last != '/')
		filePath->appendCu('/');
#endif

	filePath->append(fileName);
	return *filePath;
}

bool
findFilePath(
	sl::String* fullFilePath,
	const sl::StringRef& fileName,
	const sl::StringRef& firstDir,
	const sl::BoxList<sl::String>* dirList,
	bool doFindInCurrentDir
) {
	sl::String filePath;

	if (!firstDir.isEmpty()) {
		filePath = concatFilePath(firstDir, fileName);
		if (doesFileExist(filePath))
			return getFullFilePath(fullFilePath, filePath);
	}

	if (doFindInCurrentDir)
		if (doesFileExist(fileName))
			return getFullFilePath(fullFilePath, fileName);

	if (dirList) {
		sl::ConstBoxIterator<sl::String> dir = dirList->getHead();
		for (; dir; dir++) {
			filePath.forceCopy(*dir);
			concatFilePath(&filePath, fileName);
			if (doesFileExist(filePath))
				return getFullFilePath(fullFilePath, filePath);
		}
	}

	return err::fail(err::SystemErrorCode_ObjectNameNotFound);
}

#if (_AXL_OS_WIN)

namespace win {

using namespace sys::win;

bool
isSymbolicLink(const sl::StringRef_w& fileName) {
	UNICODE_STRING uniLinkName;
	uniLinkName.Buffer = (WCHAR*)fileName.sz();
	uniLinkName.Length = fileName.getLength() * sizeof(WCHAR);
	uniLinkName.MaximumLength = uniLinkName.Length + sizeof(WCHAR);

	OBJECT_ATTRIBUTES oa = { 0 };
	oa.Length = sizeof(oa);
	oa.RootDirectory = NULL;
	oa.ObjectName = &uniLinkName;

	Handle link; // NT uses NULL for invalid handle value
	NTSTATUS status = ntOpenSymbolicLinkObject(link.p(), GENERIC_READ, &oa);
	return NT_SUCCESS(status);
}

bool
getSymbolicLinkTarget(
	sl::String_w* targetName,
	const sl::StringRef_w& linkName
) {
	NTSTATUS status;

	UNICODE_STRING uniLinkName;
	uniLinkName.Buffer = (WCHAR*)linkName.sz();
	uniLinkName.Length = linkName.getLength() * sizeof(WCHAR);
	uniLinkName.MaximumLength = uniLinkName.Length + sizeof(WCHAR);

	OBJECT_ATTRIBUTES oa = { 0 };
	oa.Length = sizeof(oa);
	oa.RootDirectory = NULL;
	oa.ObjectName = &uniLinkName;

	Handle link; // NT uses NULL for invalid handle value
	status = ntOpenSymbolicLinkObject(link.p(), GENERIC_READ, &oa);
	if (status < 0)
		return err::fail(NtStatus(status));

	UNICODE_STRING uniTarget = { 0 };
	ULONG bufferSize = 0;

	status = ntQuerySymbolicLinkObject(link, &uniTarget, &bufferSize);
	if (status != STATUS_BUFFER_TOO_SMALL)
		return err::fail(NtStatus(status));

	wchar_t* p = targetName->createBuffer(bufferSize / sizeof(WCHAR));

	uniTarget.Buffer = p;
	uniTarget.Length = 0;
	uniTarget.MaximumLength = (USHORT)bufferSize;

	status = ntQuerySymbolicLinkObject(link, &uniTarget, &bufferSize);
	if (status < 0)
		return err::fail(NtStatus(status));

	ASSERT(uniTarget.Length <= uniTarget.MaximumLength);
	targetName->overrideLength(uniTarget.Length / sizeof(WCHAR));
	return true;
}

} // namespace win

#elif (_AXL_OS_POSIX)

bool
isSymbolicLink(const sl::StringRef& fileName) {
	struct stat fileStat;
	int result = ::lstat(fileName.sz(), &fileStat);
	return result != -1 && S_ISLNK(fileStat.st_mode);
}

bool
getSymbolicLinkTarget(
	sl::String* targetName,
	const sl::StringRef& linkName
) {
	struct stat linkStat = { 0 };

	int result = ::lstat(linkName.sz(), &linkStat);
	if (result == -1)
		return err::failWithLastSystemError();

	if (!S_ISLNK(linkStat.st_mode))
		return err::fail(EINVAL);

	size_t bufferLength = linkStat.st_size ? linkStat.st_size : PATH_MAX;

	char* p = targetName->createBuffer(bufferLength);
	if (!p)
		return false;

	result = readlink(linkName.sz(), p, bufferLength);
	if (result == -1)
		return err::failWithLastSystemError();

	ASSERT(result <= bufferLength);
	targetName->overrideLength(result);
	return true;
}

#endif

//..............................................................................

#if (_AXL_OS_WIN)

namespace win {

bool
getWindowsDir(sl::String_w* dir) {
	uint_t length = ::GetWindowsDirectoryW(NULL, 0);
	if (!length)
		return err::failWithLastSystemError();

	wchar_t* p = dir->createBuffer(length);
	if (!p)
		return false;

	length = ::GetWindowsDirectoryW(p, length + 1);
	if (!length)
		return err::failWithLastSystemError();

	dir->updateLength();
	return true;
}

bool
getSystemDir(sl::String_w* dir) {
	uint_t length = ::GetSystemDirectoryW(NULL, 0);
	if (!length)
		return err::failWithLastSystemError();

	wchar_t* p = dir->createBuffer(length);
	if (!p)
		return false;

	length = ::GetSystemDirectoryW(p, length + 1);
	if (!length)
		return err::failWithLastSystemError();

	dir->updateLength();
	return true;
}

} // namespace win

#endif

//..............................................................................

// based on:
// http://www.drdobbs.com/architecture-and-design/matching-wildcards-an-empirical-way-to-t/240169123

bool
matchWildcard(
	const sl::StringRef& string0,
	const sl::StringRef& wildcard0
) {
	const char* wildcard = wildcard0.sz();

	if (string0.isEmpty()) { // empty input shortcut
		while (*wildcard == '*')
			wildcard++;

		return *wildcard == '\0';
	}

	const char* string = string0.sz();
	const char* stringBookmark = NULL;
	const char* wildcardBookmark = NULL;
	char c;

	for (;;) {
		if (*wildcard == '*') {
			while (*++wildcard == '*')
				;

			if (!*wildcard)
				return true;

			if (*wildcard != '?') {
				while (*string != *wildcard) {
					if (!(*(++string)))
						return false;
				}
			}

			wildcardBookmark = wildcard;
			stringBookmark = string;
		} else {
			c = *string;
			if (c != *wildcard && *wildcard != '?') {
				if (wildcardBookmark) {
					if (wildcard != wildcardBookmark) {
						wildcard = wildcardBookmark;

						if (c != *wildcard) {
							string = ++stringBookmark;
							continue;
						} else {
							wildcard++;
						}
					}

					if (*string) {
						string++;
						continue;
					}
				}

				return false;
			}
		}

		string++;
		wildcard++;

		if (!*string) {
			while (*wildcard == '*')
				wildcard++;

			return !*wildcard;
		}
	}
}

//..............................................................................

} // namespace io
} // namespace axl
