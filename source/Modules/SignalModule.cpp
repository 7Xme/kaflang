#include "kaf.h"

#include "KafCore_State.h"




#define HANDLERS _kafRuntime_.signals.handlers // 105


typedef SignalsRuntimeState SignalStateT; // 110
#define SIGNAL_GLOBAL_STATE _kafRuntime_.signals















static KafIntT signal_installHandlers(void) { // 1909
#ifdef SIGPIPE
	kafOS_setSig(SIGPIPE, SIG_IGN);
#endif
#ifdef SIGXFZ
	kafOS_setSig(SIGXFZ, SIG_IGN);
#endif
#ifdef SIGXFSZ
	kafOS_setSig(SIGXFSZ, SIG_IGN);
#endif

	//KafObject* module = kafImport_importModule("_signal");
	//if (!module) {
	//	return -1;
	//}
	//KAF_DECREF(module);

	return 0;
}






KafIntT _kafSignal_init(KafIntT _installSignalHandlers) { // 1956
	SignalStateT* state = &SIGNAL_GLOBAL_STATE;

	state->defaultHandler = kafLong_fromVoidPtr((void*)SIG_DFL);
	if (state->defaultHandler == nullptr) {
		return -1;
	}

	state->ignoreHandler = kafLong_fromVoidPtr((void*)SIG_IGN);
	if (state->ignoreHandler == nullptr) {
		return -1;
	}

#ifdef _WINDOWS
	/* Create manual-reset event, initially unset */
	state->sigintEvent = (void*)CreateEvent(nullptr, TRUE, FALSE, FALSE);
	if (state->sigintEvent == nullptr) {
		//kafErr_setFromWindowsErr(0);
		return -1;
	}
#endif

	for (KafIntT signum = 1; signum < KAF_NSIG; signum++) {
		kafAtomic_storeIntRelaxed(&HANDLERS[signum].tripped, 0);
	}

	if (_installSignalHandlers) {
		if (signal_installHandlers() < 0) {
			return -1;
		}
	}

	return 0;
}









KafIntT _kafOS_isMainThread(void) { // 2046
	KafInterpreter* interp = _kafInterpreter_get();
	return kaf_threadCanHandleSignals(interp);
}


#ifdef _WINDOWS
void* _kafOS_sigintEvent() { // 2059
	SignalStateT* state = &SIGNAL_GLOBAL_STATE;
	return state->sigintEvent;
}
#endif
