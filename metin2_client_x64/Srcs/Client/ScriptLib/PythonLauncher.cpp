#include "StdAfx.h"
#include <python/frameobject.h>
#ifdef BYTE
#undef BYTE
#endif

#include "../eterPack/EterPackManager.h"
#include "PythonLauncher.h"
#include <frozen_modules.h>

CPythonLauncher::CPythonLauncher()
{
	InitStandardPythonModules();
	PyConfig config;
	PyConfig_InitPythonConfig(&config);
	config.use_frozen_modules = 1;
	PyStatus status = Py_InitializeFromConfig(&config);
	PyConfig_Clear(&config);
	if (PyStatus_Exception(status))
		Py_Initialize();
}

CPythonLauncher::~CPythonLauncher()
{
	Clear();
}

void CPythonLauncher::Clear() const
{
	if (Py_IsInitialized())
		Py_Finalize();
}

std::string g_stTraceBuffer[512];
int g_nCurTraceN = 0;

namespace
{
	const char* SafePyString(PyObject* obj, const char* fallback = "")
	{
		if (!obj)
			return fallback;
		const char* value = PyString_AsString(obj);
		if (value)
			return value;
		PyErr_Clear();
		return fallback;
	}
}

void Traceback()
{
	std::string str;

	for (int i = 0; i < g_nCurTraceN; ++i)
	{
		str.append(g_stTraceBuffer[i]);
		str.append("\n");
	}

	if (!PyErr_Occurred())
	{
		str.append("(No Python error set - failure occurred at C++ level)");
		LogBoxf("Traceback:\n\n%s\n", str.c_str());
		return;
	}

	PyObject* exc = nullptr;
	PyObject* v = nullptr;
	PyObject* tb = nullptr;

	PyErr_Fetch(&exc, &v, &tb);
	PyErr_NormalizeException(&exc, &v, &tb);

	PyObject* tbMod = PyImport_ImportModule("traceback");
	if (tbMod)
	{
		PyObject* fmtFunc = PyObject_GetAttrString(tbMod, "format_exception");
		if (fmtFunc)
		{
			PyObject* result = PyObject_CallFunction(fmtFunc, const_cast<char*>("OOO"),
				exc ? exc : Py_None,
				v ? v : Py_None,
				tb ? tb : Py_None);
			if (result && PyList_Check(result))
			{
				Py_ssize_t n = PyList_Size(result);
				for (Py_ssize_t i = 0; i < n; ++i)
				{
					PyObject* line = PyList_GetItem(result, i);
					str.append(SafePyString(line));
				}
				Py_DECREF(result);
				Py_DECREF(fmtFunc);
				Py_DECREF(tbMod);
				Py_XDECREF(exc);
				Py_XDECREF(v);
				Py_XDECREF(tb);
				TraceError("%s", str.c_str());
				LogBoxf("Traceback:\n\n%s\n", str.c_str());
				return;
			}
			Py_XDECREF(result);
			Py_DECREF(fmtFunc);
		}
		Py_DECREF(tbMod);
	}

	if (v)
	{
		PyObject* vStr = PyObject_Str(v);
		if (vStr)
		{
			str.append("Error: ");
			str.append(SafePyString(vStr));
			Py_DECREF(vStr);
		}
	}

	Py_XDECREF(exc);
	Py_XDECREF(v);
	Py_XDECREF(tb);
	TraceError("%s", str.c_str());
	LogBoxf("Traceback:\n\n%s\n", str.c_str());
}

int TraceFunc(PyObject* obj, PyFrameObject* f, int what, PyObject* arg)
{
	char szTraceBuffer[256];
	PyCodeObject* code = f ? PyFrame_GetCode(f) : nullptr;
	int lineno = f ? PyFrame_GetLineNumber(f) : 0;

	switch (what)
	{
		case PyTrace_CALL:
			if (g_nCurTraceN < 512 && code)
			{
				_snprintf(szTraceBuffer, sizeof(szTraceBuffer), "Call: File \"%s\", line %d, in %s",
					SafePyString(code->co_filename), lineno, SafePyString(code->co_name));
				g_stTraceBuffer[g_nCurTraceN++] = szTraceBuffer;
			}
			break;

		case PyTrace_RETURN:
			if (g_nCurTraceN > 0)
				--g_nCurTraceN;
			break;

		case PyTrace_EXCEPTION:
			if (g_nCurTraceN < 512 && code)
			{
				_snprintf(szTraceBuffer, sizeof(szTraceBuffer), "Exception: File \"%s\", line %d, in %s",
					SafePyString(code->co_filename), lineno, SafePyString(code->co_name));
				g_stTraceBuffer[g_nCurTraceN++] = szTraceBuffer;
			}
			break;
	}

	Py_XDECREF(code);
	return 0;
}

void CPythonLauncher::SetTraceFunc(int (*pFunc)(PyObject* obj, PyFrameObject* f, int what, PyObject* arg)) const
{
	PyEval_SetTrace(pFunc, nullptr);
}

bool CPythonLauncher::Create(const char* c_szProgramName)
{
	(void)c_szProgramName;
#if defined(_DEBUG) || defined(ENABLE_BL_TRACEBACK)
	SetTraceFunc(TraceFunc);
#endif
	m_poModule = PyImport_AddModule("__main__");
	if (!m_poModule)
		return false;

	m_poDic = PyModule_GetDict(m_poModule);

	PyObject* builtins = PyImport_ImportModule("builtins");
	if (!builtins)
		return false;

	PyModule_AddIntConstant(builtins, "TRUE", 1);
	PyModule_AddIntConstant(builtins, "FALSE", 0);
	PyDict_SetItemString(m_poDic, "__builtins__", builtins);
	Py_DECREF(builtins);

	if (!RunLine("import __main__"))
		return false;

	if (!RunLine("import sys"))
		return false;

	return true;
}

#ifndef __USE_CYTHON__
bool CPythonLauncher::RunCompiledFile(const char* c_szFileName) const
{
	FILE* fp = fopen(c_szFileName, "rb");
	if (!fp)
		return false;

	long magic = PyMarshal_ReadLongFromFile(fp);
	if (magic != PyImport_GetMagicNumber())
	{
		PyErr_SetString(PyExc_RuntimeError, "Bad magic number in .pyc file");
		fclose(fp);
		return false;
	}

	PyMarshal_ReadLongFromFile(fp); // flags
	PyMarshal_ReadLongFromFile(fp); // timestamp/hash
	PyMarshal_ReadLongFromFile(fp); // size/hash
	PyObject* v = PyMarshal_ReadLastObjectFromFile(fp);
	fclose(fp);

	if (!v || !PyCode_Check(v))
	{
		Py_XDECREF(v);
		PyErr_SetString(PyExc_RuntimeError, "Bad code object in .pyc file");
		return false;
	}

	PyObject* res = PyEval_EvalCode(v, m_poDic, m_poDic);
	Py_DECREF(v);
	if (!res)
	{
		Traceback();
		return false;
	}

	Py_DECREF(res);
	return true;
}

bool CPythonLauncher::RunMemoryTextFile(const char* c_szFileName, UINT uFileSize, const VOID* c_pvFileData) const
{
	const auto c_pcFileData = static_cast<const char*>(c_pvFileData);
	std::string stConvFileData;
	stConvFileData.reserve(uFileSize);

	for (UINT i = 0; i < uFileSize; ++i)
	{
		if (c_pcFileData[i] != 13)
			stConvFileData += c_pcFileData[i];
	}

	PyObject* pCompiledCode = Py_CompileString(stConvFileData.c_str(), c_szFileName, Py_file_input);
	if (!pCompiledCode)
		return false;

	PyObject* pResult = PyEval_EvalCode(pCompiledCode, m_poDic, m_poDic);
	Py_DECREF(pCompiledCode);
	if (!pResult)
		return false;

	Py_DECREF(pResult);
	return true;
}

bool CPythonLauncher::RunFile(const char* c_szFileName) const
{
	std::string acBufData;
	{
		CMappedFile file;
		const VOID* pvData = nullptr;
		if (!CEterPackManager::Instance().Get(file, c_szFileName, &pvData) || file.Size() == 0)
			return false;

		acBufData.resize(file.Size());
		memcpy(acBufData.data(), pvData, acBufData.size());
	}

	return RunMemoryTextFile(c_szFileName, static_cast<UINT>(acBufData.size()), acBufData.data());
}
#endif

bool CPythonLauncher::RunLine(const char* c_szSrc) const
{
	PyObject* v = PyRun_String(c_szSrc, Py_file_input, m_poDic, m_poDic);
	if (!v)
	{
		Traceback();
		return false;
	}

	Py_DECREF(v);
	return true;
}

const char* CPythonLauncher::GetError() const
{
	PyObject* exc = nullptr;
	PyObject* v = nullptr;
	PyObject* tb = nullptr;

	PyErr_Fetch(&exc, &v, &tb);
	const char* ret = SafePyString(v, "");
	Py_XDECREF(exc);
	Py_XDECREF(v);
	Py_XDECREF(tb);
	return ret;
}
