#pragma once

#include "axl_spy_Pch.h"

namespace axl {
namespace spy {

//..............................................................................

#if (_AXL_OS_WIN)

class ModuleIterator {
protected:
	struct ModuleArray: public rc::RefCount {
		size_t m_count;

		HMODULE
		getModule(size_t index) const {
			ASSERT(index < m_count);
			return ((HMODULE*)(this + 1))[index];
		}
	};

protected:
	rc::Ptr<ModuleArray> m_moduleArray;
	mutable sl::String m_moduleFileName;
	size_t m_index;

public:
	ModuleIterator() {
		m_index = 0;
	}

	ModuleIterator(const sl::ArrayRef<HMODULE>& moduleArray);

	explicit operator bool () const {
		return isValid();
	}

	bool
	isValid() const {
		return m_moduleArray && m_index < m_moduleArray->m_count;
	}

	ModuleIterator&
	operator ++ ();

	ModuleIterator
	operator ++ (int);

	void*
	getModule() const {
		return isValid() ? m_moduleArray->getModule(m_index) : NULL;
	}

	const sl::String&
	getModuleFileName() const {
		return !m_moduleFileName.isEmpty() || !isValid() ? m_moduleFileName : prepareModuleFileName();
	}

protected:
	const sl::String&
	prepareModuleFileName() const;
};

#elif (_AXL_OS_LINUX)

class ModuleIterator {
protected:
	mutable sl::StringRef m_moduleFileName;
	struct link_map* m_linkMap;

public:
	ModuleIterator() {
		m_linkMap = NULL;
	}

	ModuleIterator(struct link_map* linkMap) {
		m_linkMap = linkMap;
	}

	explicit operator bool () const {
		return m_linkMap != NULL;
	}

	ModuleIterator&
	operator ++ ();

	ModuleIterator
	operator ++ (int);

	void*
	getModule() const {
		return m_linkMap;
	}

	const sl::StringRef&
	getModuleFileName() const {
		return !m_moduleFileName.isEmpty() ? m_moduleFileName : prepareModuleFileName();
	}

protected:
	const sl::StringRef&
	prepareModuleFileName() const;
};

#elif (_AXL_OS_DARWIN)

class ModuleIterator {
protected:
	mutable void* m_module;
	mutable sl::StringRef m_moduleFileName;
	size_t m_count;
	size_t m_index;

public:
	ModuleIterator(size_t count = 0);

	explicit operator bool () const {
		return m_index < m_count;
	}

	ModuleIterator&
	operator ++ ();

	ModuleIterator
	operator ++ (int);

	void*
	getModule() const {
		return m_module ? m_module : prepareModule();
	}

	const sl::StringRef&
	getModuleFileName() const {
		return !m_moduleFileName.isEmpty() ? m_moduleFileName : prepareModuleFileName();
	}

	size_t
	getImageIndex() const {
		return m_index;
	}

protected:
	void*
	prepareModule() const;

	const sl::StringRef&
	prepareModuleFileName() const;
};

#endif

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

bool
enumerateModules(ModuleIterator* iterator);

inline
ModuleIterator
enumerateModules() {
	ModuleIterator iterator;
	enumerateModules(&iterator);
	return iterator;
}

//..............................................................................

} // namespace spy
} // namespace axl
