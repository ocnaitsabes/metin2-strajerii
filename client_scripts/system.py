import sys
import app
import dbg
import builtins
import types
import marshal
import pack
import re
import __main__

# Keep import paths deterministic for the embedded Python 3.14 runtime.
sys.path = [p for p in sys.path if isinstance(p, str)]
if "lib" not in sys.path:
	sys.path.append("lib")

# Python 2 -> 3 runtime compatibility aliases
sys.modules["__builtin__"] = builtins
sys.modules["exceptions"] = builtins
try:
	import winreg
	sys.modules["_winreg"] = winreg
except Exception:
	pass
try:
	import time as _time
	if not hasattr(_time, "clock"):
		_time.clock = _time.perf_counter
except Exception:
	pass
builtins.xrange = range
builtins.long = int
builtins.unicode = str
builtins.basestring = str
builtins.cmp = lambda a, b: (a > b) - (a < b)
builtins.apply = lambda f, args=(), kw={}: f(*args, **kw)
if not hasattr(builtins, "TRUE"):
	builtins.TRUE = 1
if not hasattr(builtins, "FALSE"):
	builtins.FALSE = 0

class TraceFile:
	def write(self, msg):
		dbg.Trace(msg)

	def flush(self):
		pass

class TraceErrorFile:
	def write(self, msg):
		dbg.TraceError(msg)
		dbg.RegisterExceptionString(msg)

	def flush(self):
		pass

class LogBoxFile:
	def __init__(self):
		self.stderrSave = sys.stderr
		self.msg = ""

	def __del__(self):
		self.restore()

	def restore(self):
		if sys:
			sys.stderr = self.stderrSave

	def write(self, msg):
		self.msg = self.msg + msg

	def show(self):
		dbg.TraceError(self.msg)
		dbg.LogBox(self.msg, "Error")

sys.stdout = TraceFile()
sys.stderr = TraceErrorFile()

_chr = builtins.chr
_SOURCE_ENCODING_RE = re.compile(br"coding[:=]\s*([-\w.]+)")

def _extract_source_encoding(data):
	for line in data.splitlines()[:2]:
		match = _SOURCE_ENCODING_RE.search(line)
		if not match:
			continue
		try:
			return match.group(1).decode("ascii")
		except Exception:
			return None
	return None

def _decode_pack_text(data):
	if isinstance(data, str):
		return data
	if isinstance(data, bytearray):
		data = bytes(data)
	elif not isinstance(data, bytes):
		data = bytes(data)

	encodings = []
	source_encoding = _extract_source_encoding(data)
	if source_encoding:
		encodings.append(source_encoding)
	encodings.extend(("utf-8-sig", "cp1252", "cp949", "latin-1"))

	seen = set()
	for encoding in encodings:
		if encoding in seen:
			continue
		seen.add(encoding)
		try:
			return data.decode(encoding)
		except (LookupError, UnicodeDecodeError):
			pass

	return data.decode("utf-8", "replace")

class pack_file_iterator(object):
	def __init__(self, packfile):
		self.pack_file = packfile

	def __next__(self):
		tmp = self.pack_file.readline()
		if tmp:
			return tmp
		raise StopIteration

	next = __next__

builtins.NEW_PACK_FILE = True
builtins.old_len = len

class pack_file(object):
	def __init__(self, filename, mode="rb"):
		assert mode in ("r", "rb")
		if not pack.Exist(filename):
			raise IOError("No file or directory: " + str(filename))
		self.mode = mode
		self.closed = False
		self.tell_size = 0
		self.data = pack.Get(filename)
		if not self.data:
			try:
				with old_open(filename, "rb") as tmp:
					self.data = tmp.read()
			except Exception:
				self.data = b""
		if mode == "r":
			self.data = _decode_pack_text(self.data)
			self.data = self.data.replace("\r\n", "\n").replace("\r", "\n")
		elif isinstance(self.data, str):
			self.data = self.data.encode("latin-1")

	def __iter__(self):
		return pack_file_iterator(self)

	def __enter__(self):
		return self

	def __exit__(self, exc_type, exc_val, exc_tb):
		self.close()
		return False

	def read(self, length=0):
		empty = b"" if self.mode == "rb" else ""
		if not self.data:
			return empty
		if length:
			tmp = self.data[:length]
			self.tell_size += old_len(tmp)
			self.data = self.data[length:]
			return tmp
		else:
			tmp = self.data
			self.tell_size += old_len(tmp)
			self.data = empty
			return tmp

	def readline(self):
		newline = b"\n" if self.mode == "rb" else "\n"
		pos = self.data.find(newline)
		if pos == -1:
			return self.read()
		return self.read(pos + 1)

	def readlines(self):
		return [x for x in self]

	def tell(self):
		return self.tell_size

	def close(self):
		self.closed = True
		self.data = b"" if self.mode == "rb" else ""

	def flush(self):
		pass

	def readable(self):
		return True

	def writable(self):
		return False

	def seekable(self):
		return False

	def seek(self, *args):
		pass

old_open = open
def custom_open(filename, mode="r", *args, **kwargs):
	if mode in ("r", "rb") and pack.Exist(filename):
		return pack_file(filename, mode)
	return old_open(filename, mode, *args, **kwargs)

builtins.pack_open = pack_file
builtins.open = custom_open
builtins.old_open = old_open
builtins.new_open = custom_open

_ModuleType = type(sys)
old_import = builtins.__import__

def _process_result(code, fqname):
	is_module = isinstance(code, _ModuleType)
	if is_module:
		module = code
	else:
		module = types.ModuleType(fqname)

	sys.modules[fqname] = module

	if not is_module:
		exec(code, module.__dict__)

	module = sys.modules[fqname]
	module.__name__ = fqname
	return module

module_do = lambda x: None

class LocaleInfoWrapper(object):
	def __init__(self, wrapped, module_name):
		self.wrapped = wrapped
		self.module_name = module_name

	def __getattr__(self, name):
		try:
			return getattr(self.wrapped, name)
		except AttributeError:
			dbg.TraceError("LocaleInfoWrapper AttributeError {}.{}".format(self.module_name, name))
			return name

def __hybrid_import(name, globals=None, locals=None, fromlist=(), level=0):
	if level == 0:
		filename = name + ".py"
		if pack.Exist(filename):
			for mname, module in list(sys.modules.items()):
				if mname.lower() == name.lower():
					return module

			dbg.Tracen("importing from pack %s" % name)
			code = compile(pack_file(filename, "r").read(), filename, "exec")
			newmodule = _process_result(code, name)
			module_do(newmodule)
			if name.lower() in ("localeinfo", "uiscriptlocale"):
				newmodule = LocaleInfoWrapper(newmodule, name)
				sys.modules[name] = newmodule
			return newmodule

	return old_import(name, globals, locals, fromlist, level)

def splitext(p):
	root, ext = "", ""
	for c in p:
		if c in ["/"]:
			root, ext = root + ext + c, ""
		elif c == ".":
			if ext:
				root, ext = root + ext, c
			else:
				ext = c
		elif ext:
			ext = ext + c
		else:
			root = root + c
	return root, ext

def __IsCompiledFile__(sFileName):
	sBase, sExt = splitext(sFileName)
	sExt = sExt.lower()
	return 1 if sExt in (".pyc", ".pyo") else 0

def __LoadTextFile__(sFileName):
	sText = custom_open(sFileName, "r").read()
	return compile(sText, sFileName, "exec")

def __LoadCompiledFile__(sFileName):
	kFile = custom_open(sFileName, "rb")
	kFile.read(16)
	kData = kFile.read()
	return marshal.loads(kData)

def execfile(fileName, ns_dict=None):
	if ns_dict is None:
		ns_dict = __main__.__dict__
	if __IsCompiledFile__(fileName):
		code = __LoadCompiledFile__(fileName)
	else:
		code = __LoadTextFile__(fileName)
	exec(code, ns_dict)

builtins.__import__ = __hybrid_import
builtins.execfile = execfile

def GetExceptionString(excTitle):
	(excType, excMsg, excTraceBack) = sys.exc_info()
	import traceback
	try:
		lines = traceback.format_exception(excType, excMsg, excTraceBack)
		return "\n" + "".join(lines) + "\n%s - %s:%s\n" % (excTitle, excType, excMsg)
	except Exception:
		return "\n%s - %s:%s\n" % (excTitle, excType, excMsg)

def ShowException(excTitle):
	excText = GetExceptionString(excTitle)
	dbg.TraceError(excText)
	app.Abort()
	return 0

def RunMainScript(name):
	try:
		execfile(name, __main__.__dict__)
	except RuntimeError as msg:
		msg = str(msg)
		import localeInfo
		if getattr(localeInfo, "error", None):
			msg = localeInfo.error.get(msg, msg)
		dbg.TraceError(msg)
		dbg.LogBox(msg)
		app.Abort()
	except Exception:
		msg = GetExceptionString("Run")
		try:
			with old_open("py_err.txt", "w", encoding="utf-8") as _ef:
				_ef.write(msg)
		except Exception:
			pass
		dbg.TraceError(msg)
		dbg.LogBox(msg)
		app.Abort()

import debugInfo
debugInfo.SetDebugMode(__DEBUG__)

loginMark = "-cs"
app.__COMMAND_LINE__ = __COMMAND_LINE__
RunMainScript("prototype.py")
