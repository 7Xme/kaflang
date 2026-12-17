#pragma once


extern KafIntT
kafRun_simpleFileObject(FILE*, KafObject*, KafIntT, KafCompilerFlags*); // 11


extern KafIntT
kafRun_fileObject(FILE*, KafObject*, KafIntT, KafCompilerFlags*); // 17






extern const char* _kaf_sourceAsString(KafObject*, const char*, const char*,
	KafCompilerFlags*, KafObject**);
