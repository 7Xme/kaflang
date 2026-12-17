#pragma once



KAFAPI_FUNC(KafIntT) _kafSet_nextEntry(KafObject* , KafSizeT* , KafObject** , KafHashT* ); // 12


KAFAPI_FUNC(KafIntT) _kafSet_nextEntryRef(KafObject*, KafSizeT*, KafObject**, KafHashT*); // 19


KAFAPI_FUNC(KafIntT) _kafSet_update(KafObject*, KafObject*); // 26


KAFAPI_FUNC(KafIntT) _kafSet_contains(KafSetObject*, KafObject*);
