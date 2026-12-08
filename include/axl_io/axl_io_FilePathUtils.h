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

#pragma once

#define _AXL_IO_FILEPATHUTILS_H

#include "axl_io_Pch.h"

namespace axl {
namespace io {

//..............................................................................

bool
getTempDir(sl::String* dir);

inline
sl::String
getTempDir() {
	sl::String dir;
	getTempDir(&dir);
	return dir;
}

bool
getHomeDir(sl::String* dir);

inline
sl::String
getHomeDir() {
	sl::String dir;
	getHomeDir(&dir);
	return dir;
}

bool
getCurrentDir(sl::String* dir);

inline
sl::String
getCurrentDir() {
	sl::String dir;
	getCurrentDir(&dir);
	return dir;
}

bool
setCurrentDir(const sl::StringRef& dir);

bool
createTempFile(
	sl::String* fileName,
	const sl::StringRef& dir = NULL,
	const sl::StringRef& prefix = NULL
);

inline
sl::String
createTempFile(
	const sl::StringRef& dir = NULL,
	const sl::StringRef& prefix = NULL
) {
	sl::String fileName;
	createTempFile(&fileName, dir, prefix);
	return fileName;
}

bool
getExeFilePath(sl::String* filePath);

inline
sl::String
getExeFilePath() {
	sl::String filePath;
	getExeFilePath(&filePath);
	return filePath;
}

bool
getExeDir(sl::String* dir);

inline
sl::String
getExeDir() {
	sl::String dir;
	getExeDir(&dir);
	return dir;
}

bool
doesFileExist(const sl::StringRef& fileName);

bool
ensureDirExists(const sl::StringRef& fileName);

bool
isDir(const sl::StringRef& fileName);

inline
bool
isAbsolutePath(const sl::StringRef& fileName) {
#if (_AXL_OS_WIN)
	return !fileName.isEmpty() && (
		fileName[0] == '/' ||
		fileName[0] == '\\' ||
		fileName.getLength() >= 2 && fileName[1] == ':'
	);
#else
	return fileName.isPrefix('/');
#endif
}

bool
getFullFilePath(
	sl::String* filePath,
	const sl::StringRef& fileName
);

inline
sl::String
getFullFilePath(const sl::StringRef& fileName) {
	sl::String filePath;
	getFullFilePath(&filePath, fileName);
	return filePath;
}

bool
getDir(
	sl::String* dir,
	const sl::StringRef& filePath
);

inline
sl::String
getDir(const sl::StringRef& filePath) {
	sl::String dir;
	getDir(&dir, filePath);
	return dir;
}

bool
getFileName(
	sl::String* fileName,
	const sl::StringRef& filePath
);

inline
sl::String
getFileName(const sl::StringRef& filePath) {
	sl::String fileName;
	getFileName(&fileName, filePath);
	return fileName;
}

bool
getExtension(
	sl::String* extension,
	const sl::StringRef& filePath
);

inline
sl::String
getExtension(const sl::StringRef& filePath) {
	sl::String extension;
	getExtension(&extension, filePath);
	return extension;
}

sl::String
concatFilePath(
	sl::String* filePath,
	const sl::StringRef& fileName
);

inline
sl::String
concatFilePath(
	const sl::StringRef& dir,
	const sl::StringRef& fileName
) {
	sl::String filePath = dir;
	return concatFilePath(&filePath, fileName);
}

bool
findFilePath(
	sl::String* fullFilePath,
	const sl::StringRef& fileName,
	const sl::StringRef& firstDir,
	const sl::BoxList<sl::String>* dirList,
	bool doFindInCurrentDir = true
);

inline
bool
findFilePath(
	sl::String* fullFilePath,
	const sl::StringRef& fileName,
	const sl::BoxList<sl::String>* dirList,
	bool doFindInCurrentDir = true
) {
	return findFilePath(fullFilePath, fileName, NULL, dirList, doFindInCurrentDir);
}

inline
sl::String
findFilePath(
	const sl::StringRef& fileName,
	const sl::StringRef& firstDir,
	const sl::BoxList<sl::String>* dirList,
	bool doFindInCurrentDir = true
) {
	sl::String fullFilePath;
	findFilePath(&fullFilePath, fileName, firstDir, dirList, doFindInCurrentDir);
	return fullFilePath;
}

inline
sl::String
findFilePath(
	const sl::StringRef& fileName,
	const sl::BoxList<sl::String>* dirList,
	bool doFindInCurrentDir = true
) {
	sl::String fullFilePath;
	findFilePath(&fullFilePath, fileName, NULL, dirList, doFindInCurrentDir);
	return fullFilePath;
}

bool
isSymbolicLink(const sl::StringRef& fileName);

bool
getSymbolicLinkTarget(
	sl::String* targetName,
	const sl::StringRef& linkName
);

inline
sl::String
getSymbolicLinkTarget(const sl::StringRef& linkName) {
	sl::String targetName;
	getSymbolicLinkTarget(&targetName, linkName);
	return targetName;
}

bool
matchWildcard(
	const sl::StringRef& string0,
	const sl::StringRef& wildcard
);

//..............................................................................

#if (_AXL_OS_WIN)

namespace win {

bool
isSymbolicLink(const sl::StringRef_w& fileName);

bool
getSymbolicLinkTarget(
	sl::String_w* targetName,
	const sl::StringRef_w& linkName
);

inline
sl::String_w
getSymbolicLinkTarget(const sl::StringRef_w& linkName) {
	sl::String_w targetName;
	getSymbolicLinkTarget(&targetName, linkName);
	return targetName;
}

bool
getWindowsDir(sl::String_w* dir);

inline
sl::String_w
getWindowsDir() {
	sl::String_w dir;
	getWindowsDir(&dir);
	return dir;
}

bool
getSystemDir(sl::String_w* dir);

inline
sl::String_w
getSystemDir() {
	sl::String_w dir;
	getSystemDir(&dir);
	return dir;
}

} // namespace win

inline
bool
isSymbolicLink(const sl::StringRef& fileName) {
	char buffer[256];
	sl::String_w fileName_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	fileName_w = fileName;
	return win::isSymbolicLink(fileName_w);
}

inline
bool
getSymbolicLinkTarget(
	sl::String* targetName,
	const sl::StringRef& linkName
) {
	char buffer[256];
	sl::String_w linkName_w(mem::StorageKind_Transient, buffer, sizeof(buffer));
	sl::String_w targetName_w;
	linkName_w = linkName;
	bool result = win::getSymbolicLinkTarget(&targetName_w, linkName_w);
	if (!result)
		return false;

	*targetName = targetName_w;
	return true;
}

#endif

} // namespace io
} // namespace axl
