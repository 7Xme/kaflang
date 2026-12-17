#include <kaf.h>
#include <Marshal.h>

#include "KafCore_FileUtils.h"
#include "KafCore_Memory.h"
#include <KafCore_Import.h>

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef _WINDOWS
#  include <locale.h>
#  include <windows.h>
#else
#  include <unistd.h>
#endif

static const struct Frozen _noModules_[] = {
	{0, 0, 0} /* sentinel */
};
static const struct ModuleAlias _aliases_[] = {
	{0, 0} /* sentinel */
};

const struct Frozen* _kafImportFrozenBootstrap_;
const struct Frozen* _kafImportFrozenStdlib_;
const struct Frozen* _kafImportFrozenTest_;
const struct Frozen* _kafImportFrozenModules_;
const struct ModuleAlias* _kafImportFrozenAliases_;

static const char _header_[] =
"/* تم إنشائه هذا الملف بشكل تلقيائي عن طريق البرنامج source/FreezeModule/FreezeModule.cpp */";


static void runtime_init(void) {
	KafConfig config;
	kafConfig_initIsolatedConfig(&config);

	config.siteImport = 0;

	//* kaf
	// يجب تهيئة ذاكرة كاف العامة قبل البدأ بالبرنامج
	//	لأنه سيتم أستخدامها خلال كامل البرنامج
	if (kaf_mainMemoryInit() < 1) {
		return;
	}
	//* kaf

	KafStatus status;
	status = kafConfig_setString(&config, &config.programName,
		L"./FreezeModule");
	if (kafStatus_exception(status)) {
		kafConfig_clear(&config);
		kaf_exitStatusException(status);
	}

	/* Don't install importlib, since it could execute outdated bytecode. */
	config.installImportLib = 0;
	config.initMain = 0;

	status = kaf_initFromConfig(&config);
	kafConfig_clear(&config);
	if (kafStatus_exception(status)) {
		kaf_exitStatusException(status);
	}
}

static const char* read_text(const char* inpath) {
	FILE* infile = fopen(inpath, "rb");
	if (infile == nullptr) {
		fprintf(stderr, "لا يمكن فتح '%s' للقراءة\n", inpath);
		return nullptr;
	}

	class KafStatStruct stat;
	if (_kafFStat_noraise(fileno(infile), &stat)) {
		fprintf(stderr, "cannot fstat '%s'\n", inpath);
		fclose(infile);
		return nullptr;
	}
	size_t text_size = (size_t)stat.st_size;

	char* text = (char*)malloc(text_size + 1);
	if (text == nullptr) {
		fprintf(stderr, "could not allocate %ld bytes\n", (long)text_size);
		fclose(infile);
		return nullptr;
	}
	size_t n = fread(text, 1, text_size, infile);
	fclose(infile);

	if (n < text_size) {
		fprintf(stderr, "read too short: got %ld instead of %ld bytes\n",
			(long)n, (long)text_size);
		free(text);
		return nullptr;
	}

	text[text_size] = '\0';
	return (const char*)text;
}

static KafObject* compile_andMarshal(const char* name, const char* text) {
	char* filename = (char*)malloc(strlen(name) + 12);
	if (filename == nullptr) {
		//return kafErr_noMemory();
		return nullptr;
	}
	sprintf(filename, "<مصرف %s>", name); // مُصَرَّف
	KafObject* code = kaf_compileStringExFlags(text, filename,
		KAF_FILE_INPUT, nullptr, 0);
	free(filename);
	if (code == nullptr) {
		return nullptr;
	}

	KafObject* marshalled = kafMarshal_writeObjectToString(code, KAF_MARSHAL_VERSION);
	KAF_CLEAR(code);
	if (marshalled == nullptr) {
		return nullptr;
	}

	return marshalled;
}

static char* get_varname(const char* name, const char* prefix) {
	size_t n = strlen(prefix);
	char* varname = (char*)malloc(strlen(name) + n + 1);
	if (varname == nullptr) {
		return nullptr;
	}
	(void)strcpy(varname, prefix);
	for (size_t i = 0; name[i] != '\0'; i++) {
		if (name[i] == '.') {
			varname[n++] = '_';
		}
		else {
			varname[n++] = name[i];
		}
	}
	varname[n] = '\0';
	return varname;
}

static void write_code(FILE* outfile, KafObject* marshalled, const char* varname) {
	unsigned char* data = (unsigned char*)KAFBYTES_AS_STRING(marshalled);
	size_t data_size = KAFBYTES_GET_SIZE(marshalled);

	fprintf(outfile, "const unsigned char %s[] = {\n", varname);
	for (size_t n = 0; n < data_size; n += 16) {
		size_t i, end = KAF_MIN(n + 16, data_size);
		fprintf(outfile, "    ");
		for (i = n; i < end; i++) {
			fprintf(outfile, "%u,", (unsigned int)data[i]);
		}
		fprintf(outfile, "\n");
	}
	fprintf(outfile, "};\n");
}

static int write_frozen(const char* outpath, const char* inpath,
	const char* name, KafObject* marshalled) {
	FILE* outfile = fopen(outpath, "w");
	if (outfile == nullptr) {
		fprintf(stderr, "cannot open '%s' for writing\n", outpath);
		return -1;
	}

	fprintf(outfile, "%s\n", _header_);
	char* arrayname = get_varname(name, "_KAF_M__");
	if (arrayname == nullptr) {
		fprintf(stderr, "memory error: could not allocate varname\n");
		fclose(outfile);
		return -1;
	}
	write_code(outfile, marshalled, arrayname);
	free(arrayname);

	if (ferror(outfile)) {
		fprintf(stderr, "error when writing to '%s'\n", outpath);
		fclose(outfile);
		return -1;
	}
	fclose(outfile);
	return 0;
}

static int freeze_main(int argc, char* argv[]) {
	const char* name, * inpath, * outpath;

	_kafImportFrozenBootstrap_ = _noModules_;
	_kafImportFrozenStdlib_ = _noModules_;
	_kafImportFrozenTest_ = _noModules_;
	_kafImportFrozenModules_ = nullptr;
	_kafImportFrozenAliases_ = _aliases_;

	if (argc != 4) {
		fprintf(stderr, "need to specify the name, input and output paths\n");
		return 2;
	}
	name = argv[1];
	inpath = argv[2];
	outpath = argv[3];

	runtime_init();

	const char* text = read_text(inpath);
	if (text == nullptr) {
		goto error;
	}

	KafObject* marshalled; marshalled = compile_andMarshal(name, text);
	free((char*)text);
	if (marshalled == nullptr) {
		goto error;
	}

	int res; res = write_frozen(outpath, inpath, name, marshalled);
	KAF_DECREF(marshalled);
	if (res != 0) {
		goto error;
	}

	kaf_finalize();
	return 0;

error:
	kafErr_print();
	kaf_finalize();
	return 1;
}

#ifdef _WINDOWS
int wmain(int argc, wchar_t* wargv[]) {
	setlocale(LC_ALL, ".UTF-8");

	char** argv = (char**)calloc(argc + 1, sizeof(char*));
	if (!argv) return 2;

	for (int i = 0; i < argc; i++) {
		int n = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, nullptr, 0, nullptr, nullptr);
		if (n <= 0) return 2;
		argv[i] = (char*)malloc(n);
		if (!argv[i]) return 2;
		WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, argv[i], n, nullptr, nullptr);
	}

	int r = freeze_main(argc, argv);
	return r;
}
#else
int main(int argc, char* argv[]) {
	return freeze_main(argc, argv);
}
#endif
