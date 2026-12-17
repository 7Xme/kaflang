#pragma once







static inline KafHashT kaf_hashPointerRaw(const void* _ptr) { // 9
	uintptr_t x = (uintptr_t)_ptr;
	x = (x >> 4) | (x << (8 * sizeof(uintptr_t) - 4));
	return (KafHashT)x;
}







KafHashT kaf_hashBuffer(const void*, KafSizeT); // 24





union KafHashSecretT { // 45
	/* ensure 24 bytes */
	unsigned char uc[24]{};
	/* two KafHashT for FNV */
	struct {
		KafHashT prefix{};
		KafHashT suffix{};
	} fnv;
	/* two uint64 for SipHash24 */
	struct {
		uint64_t k0{};
		uint64_t k1{};
	} sipHash;
	/* a different (!) KafHashT for small string optimization */
	struct {
		unsigned char padding[16]{};
		KafHashT suffix{};
	} djbx33a;
	struct {
		unsigned char padding[16];
		KafHashT hashSalt{};
	} expat;
};




class KafHashRuntimeState { // 74
public:
	struct {
	#ifndef _WINDOWS
		KafIntT fd{};
		dev_t st_dev{};
		ino_t st_ino{};
	#else
		// This is a placeholder so the struct isn't empty on Windows.
		KafIntT notUsed{};
	#endif
	} urandomCache;
};
