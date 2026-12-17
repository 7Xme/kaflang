#pragma once



static inline KafManagedBufferObject* mbuf_alloc(void) { // 71
	KafManagedBufferObject* mbuf{};

	mbuf = (KafManagedBufferObject*)
		KAFOBJECT_GC_NEW(KafManagedBufferObject, &_kafManagedBufferType_);
	if (mbuf == nullptr)
		return nullptr;
	mbuf->flags = 0;
	mbuf->exports = 0;
	mbuf->master.obj = nullptr;
	KAFOBJECT_GC_TRACK(mbuf);

	return mbuf;
}

static void mbuf_release(KafManagedBufferObject* _self) { // 106
	if (_self->flags & KAF_MANAGED_BUFFER_RELEASED)
		return;

	_self->flags |= KAF_MANAGED_BUFFER_RELEASED;

	KAFOBJECT_GC_UNTRACK(_self);
	kafBuffer_release(&_self->master);
}



KafTypeObject _kafManagedBufferType_ = { // 147
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "managedbuffer",
	.basicSize = sizeof(KafManagedBufferObject),
	//.dealloc = mbuf_dealloc,
	.getAttro = kafObject_genericGetAttr,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC,
	//.traverse = mbuf_traverse,
	//.clear = mbuf_clear,
};


#define HAVE_PTR(_suboffsets, _dim) (_suboffsets && _suboffsets[_dim] >= 0) // 227
// 229
#define ADJUST_PTR(_ptr, _suboffsets, _dim) \
    (HAVE_PTR(_suboffsets, _dim) ? *((char**)_ptr) + _suboffsets[_dim] : _ptr)


// 233
#define MV_C_CONTIGUOUS(flags) (flags&(KAF_MEMORYVIEW_SCALAR|KAF_MEMORYVIEW_C))
#define MV_F_CONTIGUOUS(flags) \
    (flags&(KAF_MEMORYVIEW_SCALAR|KAF_MEMORYVIEW_FORTRAN))
#define MV_ANY_CONTIGUOUS(flags) \
    (flags&(KAF_MEMORYVIEW_SCALAR|KAF_MEMORYVIEW_C|KAF_MEMORYVIEW_FORTRAN))

#define MV_CONTIGUOUS_NDIM1(_view) \
    ((_view)->shape[0] == 1 or (_view)->strides[0] == (_view)->itemSize)

// 244
#define REQ_INDIRECT(flags) ((flags&KAFBUF_INDIRECT) == KAFBUF_INDIRECT)
#define REQ_C_CONTIGUOUS(flags) ((flags&KAFBUF_C_CONTIGUOUS) == KAFBUF_C_CONTIGUOUS)
#define REQ_F_CONTIGUOUS(flags) ((flags&KAFBUF_F_CONTIGUOUS) == KAFBUF_F_CONTIGUOUS)
#define REQ_ANY_CONTIGUOUS(flags) ((flags&KAFBUF_ANY_CONTIGUOUS) == KAFBUF_ANY_CONTIGUOUS)
#define REQ_STRIDES(flags) ((flags&KAFBUF_STRIDES) == KAFBUF_STRIDES)
#define REQ_SHAPE(flags) ((flags&KAFBUF_ND) == KAFBUF_ND)
#define REQ_WRITABLE(flags) (flags&KAFBUF_WRITABLE)
#define REQ_FORMAT(flags) (flags&KAFBUF_FORMAT)



#define HAVE_SUBOFFSETS_IN_LAST_DIM(_view) \
    (_view->subOffsets and _view->subOffsets[_view->nDim-1] >= 0)

static inline KafIntT lastDim_isContiguous(const KafBuffer* dest,
	const KafBuffer* src) { // 271
	return (!HAVE_SUBOFFSETS_IN_LAST_DIM(dest) and
		!HAVE_SUBOFFSETS_IN_LAST_DIM(src) and
		dest->strides[dest->nDim - 1] == dest->itemSize and
		src->strides[src->nDim - 1] == src->itemSize);
}

static inline KafIntT equiv_format(const KafBuffer* dest,
	const KafBuffer* src) { // 287
	const char* dfmt, * sfmt;

	dfmt = dest->format[0] == '@' ? dest->format + 1 : dest->format;
	sfmt = src->format[0] == '@' ? src->format + 1 : src->format;

	if (strcmp(dfmt, sfmt) != 0 or
		dest->itemSize != src->itemSize) {
		return 0;
	}

	return 1;
}

static inline KafIntT equiv_shape(const KafBuffer* dest,
	const KafBuffer* src) { // 307
	KafIntT i{};

	if (dest->nDim != src->nDim)
		return 0;

	for (i = 0; i < dest->nDim; i++) {
		if (dest->shape[i] != src->shape[i])
			return 0;
		if (dest->shape[i] == 0)
			break;
	}

	return 1;
}

static KafIntT equiv_structure(const KafBuffer* dest,
	const KafBuffer* src) { // 327
	if (!equiv_format(dest, src) ||
		!equiv_shape(dest, src)) {
		kafErr_setString(_kafExcValueError_,
			"memoryview assignment: lvalue and rvalue have different "
			"structures");
		return 0;
	}

	return 1;
}


static void copy_base(const KafSizeT* shape, KafSizeT itemsize,
	char* dptr, const KafSizeT* dstrides, const KafSizeT* dsuboffsets,
	char* sptr, const KafSizeT* sstrides, const KafSizeT* ssuboffsets,
	char* mem) { // 344
	if (mem == NULL) { /* contiguous */
		KafSizeT size = shape[0] * itemsize;
		if (dptr + size < sptr || sptr + size < dptr)
			memcpy(dptr, sptr, size); /* no overlapping */
		else
			memmove(dptr, sptr, size);
	}
	else {
		char* p;
		KafSizeT i;
		for (i = 0, p = mem; i < shape[0]; p += itemsize, sptr += sstrides[0], i++) {
			char* xsptr = ADJUST_PTR(sptr, ssuboffsets, 0);
			memcpy(p, xsptr, itemsize);
		}
		for (i = 0, p = mem; i < shape[0]; p += itemsize, dptr += dstrides[0], i++) {
			char* xdptr = ADJUST_PTR(dptr, dsuboffsets, 0);
			memcpy(xdptr, p, itemsize);
		}
	}

}

static void copy_rec(const KafSizeT* shape, KafSizeT ndim, KafSizeT itemsize,
	char* dptr, const KafSizeT* dstrides, const KafSizeT* dsuboffsets,
	char* sptr, const KafSizeT* sstrides, const KafSizeT* ssuboffsets,
	char* mem) { // 374
	KafSizeT i;

	if (ndim == 1) {
		copy_base(shape, itemsize,
			dptr, dstrides, dsuboffsets,
			sptr, sstrides, ssuboffsets,
			mem);
		return;
	}

	for (i = 0; i < shape[0]; dptr += dstrides[0], sptr += sstrides[0], i++) {
		char* xdptr = ADJUST_PTR(dptr, dsuboffsets, 0);
		char* xsptr = ADJUST_PTR(sptr, ssuboffsets, 0);

		copy_rec(shape + 1, ndim - 1, itemsize,
			xdptr, dstrides + 1, dsuboffsets ? dsuboffsets + 1 : nullptr,
			xsptr, sstrides + 1, ssuboffsets ? ssuboffsets + 1 : nullptr,
			mem);
	}
}


static KafIntT copy_buffer(const KafBuffer* dest,
	const KafBuffer* src) { // 437
	char* mem = nullptr;

	if (!equiv_structure(dest, src))
		return -1;

	if (!lastDim_isContiguous(dest, src)) {
		mem = (char*)kafMem_dataAlloc(dest->shape[dest->nDim - 1] * dest->itemSize);
		if (mem == nullptr) {
			//kafErr_noMemory();
			return -1;
		}
	}

	copy_rec(dest->shape, dest->nDim, dest->itemSize,
		(char*)dest->buf, dest->strides, dest->subOffsets,
		(char*)src->buf, src->strides, src->subOffsets,
		mem);

	if (mem)
		kafMem_dataFree(mem);

	return 0;
}


static inline void initStrides_fromShape(KafBuffer* view) { // 467
	KafSizeT i{};

	view->strides[view->nDim - 1] = view->itemSize;
	for (i = view->nDim - 2; i >= 0; i--)
		view->strides[i] = view->strides[i + 1] * view->shape[i + 1];
}



static inline void initFortranStrides_fromShape(KafBuffer* view) { // 480
	KafSizeT i{};

	view->strides[0] = view->itemSize;
	for (i = 1; i < view->nDim; i++)
		view->strides[i] = view->strides[i - 1] * view->shape[i - 1];
}


static KafIntT buffer_toContiguous(char* mem,
	const KafBuffer* src, char order) { // 496
	KafBuffer dest{};
	KafSizeT* strides{};
	KafIntT ret{};

	strides = (KafSizeT*)kafMem_dataAlloc(src->nDim * (sizeof * src->strides));
	if (strides == nullptr) {
		//kafErr_noMemory();
		return -1;
	}

	/* initialize dest */
	dest = *src;
	dest.buf = mem;

	dest.strides = strides;
	if (order == 'C' || order == 'A') {
		initStrides_fromShape(&dest);
	}
	else {
		initFortranStrides_fromShape(&dest);
	}

	dest.subOffsets = nullptr;

	ret = copy_buffer(&dest, src);

	kafMem_dataFree(strides);
	return ret;
}


static inline void init_sharedValues(KafBuffer* dest, const KafBuffer* src) { // 542
	dest->obj = src->obj;
	dest->buf = src->buf;
	dest->len = src->len;
	dest->itemSize = src->itemSize;
	dest->readonly = src->readonly;
	src->format ? dest->format = src->format : dest->format = (char*)"B";
	dest->internal = src->internal;
}

static void init_shapeStrides(KafBuffer* dest, const KafBuffer* src) { // 555
	KafSizeT i{};

	if (src->nDim == 0) {
		dest->shape = nullptr;
		dest->strides = nullptr;
		return;
	}
	if (src->nDim == 1) {
		dest->shape[0] = src->shape ? src->shape[0] : src->len / src->itemSize;
		dest->strides[0] = src->strides ? src->strides[0] : src->itemSize;
		return;
	}

	for (i = 0; i < src->nDim; i++)
		dest->shape[i] = src->shape[i];
	if (src->strides) {
		for (i = 0; i < src->nDim; i++)
			dest->strides[i] = src->strides[i];
	}
	else {
		initStrides_fromShape(dest);
	}
}

static inline void init_subOffsets(KafBuffer* dest, const KafBuffer* src) { // 582
	KafSizeT i{};

	if (src->subOffsets == nullptr) {
		dest->subOffsets = nullptr;
		return;
	}
	for (i = 0; i < src->nDim; i++)
		dest->subOffsets[i] = src->subOffsets[i];
}

static void init_flags(KafMemoryViewObject* _mv) { // 610
	const KafBuffer* view = &_mv->view;
	KafIntT flags = 0;

	switch (view->nDim) {
	case 0:
		flags |= (KAF_MEMORYVIEW_SCALAR | KAF_MEMORYVIEW_C |
			KAF_MEMORYVIEW_FORTRAN);
		break;
	case 1:
		if (MV_CONTIGUOUS_NDIM1(view))
			flags |= (KAF_MEMORYVIEW_C | KAF_MEMORYVIEW_FORTRAN);
		break;
	default:
		if (kafBuffer_isContiguous(view, 'C'))
			flags |= KAF_MEMORYVIEW_C;
		if (kafBuffer_isContiguous(view, 'F'))
			flags |= KAF_MEMORYVIEW_FORTRAN;
		break;
	}

	if (view->subOffsets) {
		flags |= KAF_MEMORYVIEW_PIL;
		flags &= ~(KAF_MEMORYVIEW_C | KAF_MEMORYVIEW_FORTRAN);
	}

	_mv->flags = flags;
}

static inline KafMemoryViewObject* memory_alloc(KafIntT ndim) { // 643
	KafMemoryViewObject* mv{};

	mv = (KafMemoryViewObject*)
		KAFOBJECT_GC_NEWVAR(KafMemoryViewObject, &_kafMemoryViewType_, 3 * ndim);
	if (mv == nullptr)
		return nullptr;

	mv->mbuf = nullptr;
	mv->hash = -1;
	mv->flags = 0;
	mv->exports = 0;
	mv->view.nDim = ndim;
	mv->view.shape = mv->array;
	mv->view.strides = mv->array + ndim;
	mv->view.subOffsets = mv->array + 2 * ndim;
	mv->weakRefList = nullptr;

	KAFOBJECT_GC_TRACK(mv);
	return mv;
}

static KafObject* mbuf_addView(KafManagedBufferObject* _mbuf, const KafBuffer* _src) { // 675
	KafMemoryViewObject* mv{};
	KafBuffer* dest{};

	if (_src == nullptr)
		_src = &_mbuf->master;

	if (_src->nDim > KAFBUF_MAX_NDIM) {
		kafErr_setString(_kafExcValueError_,
			"memoryview: number of dimensions must not exceed "
			KAF_STRINGIFY(KAFBUF_MAX_NDIM));
		return nullptr;
	}

	mv = memory_alloc(_src->nDim);
	if (mv == nullptr)
		return nullptr;

	dest = &mv->view;
	init_sharedValues(dest, _src);
	init_shapeStrides(dest, _src);
	init_subOffsets(dest, _src);
	init_flags(mv);

	mv->mbuf = (KafManagedBufferObject*)KAF_NEWREF(_mbuf);
	_mbuf->exports++;

	return (KafObject*)mv;
}




KafObject* kafMemoryView_fromMemory(char* _mem,
	KafSizeT _size, KafIntT _flags) { // 740
	KafManagedBufferObject* mbuf{};
	KafObject* mv{};
	KafIntT readonly{};

	mbuf = mbuf_alloc();
	if (mbuf == nullptr)
		return nullptr;

	readonly = (_flags == KAFBUF_WRITE) ? 0 : 1;
	(void)kafBuffer_fillInfo(&mbuf->master, nullptr, _mem, _size, readonly,
		KAFBUF_FULL_RO);

	mv = mbuf_addView(mbuf, nullptr);
	KAF_DECREF(mbuf);

	return mv;
}

KafObject* kafMemoryView_fromBuffer(const KafBuffer* _info) { // 769
	KafManagedBufferObject* mbuf{};
	KafObject* mv{};

	if (_info->buf == nullptr) {
		kafErr_setString(_kafExcValueError_,
			"kafMemoryView_fromBuffer(): info->buf يجب أن لا تكون فارغة");
		return nullptr;
	}

	mbuf = mbuf_alloc();
	if (mbuf == nullptr)
		return nullptr;

	mbuf->master = *_info;
	mbuf->master.obj = nullptr;

	mv = mbuf_addView(mbuf, nullptr);
	KAF_DECREF(mbuf);

	return mv;
}





class KafBufferFull { // 1043
public:
	KafBuffer view{};
	KafSizeT array[1]{};
};

KafIntT kafBuffer_toContiguous(void* _buf,
	const KafBuffer* _src, KafSizeT _len, char _order) { // 1049
	KafBufferFull* fb{};
	KafIntT ret{};

	if (_len != _src->len) {
		kafErr_setString(_kafExcValueError_,
			"kafBuffer_toContiguous: len != view->len");
		return -1;
	}

	if (kafBuffer_isContiguous(_src, _order)) {
		memcpy((char*)_buf, _src->buf, _len);
		return 0;
	}

	fb = (KafBufferFull*)kafMem_dataAlloc(sizeof * fb + 3 * _src->nDim * (sizeof * fb->array));
	if (fb == nullptr) {
		//kafErr_noMemory();
		return -1;
	}
	fb->view.nDim = _src->nDim;
	fb->view.shape = fb->array;
	fb->view.strides = fb->array + _src->nDim;
	fb->view.subOffsets = fb->array + 2 * _src->nDim;

	init_sharedValues(&fb->view, _src);
	init_shapeStrides(&fb->view, _src);
	init_subOffsets(&fb->view, _src);

	_src = &fb->view;

	ret = buffer_toContiguous((char*)_buf, _src, _order);
	kafMem_dataFree(fb);
	return ret;
}




static void _memory_release(KafMemoryViewObject* _self) { // 1098
	if (_self->flags & KAF_MEMORYVIEW_RELEASED)
		return;

	_self->flags |= KAF_MEMORYVIEW_RELEASED;
	if (--_self->mbuf->exports == 0) {
		mbuf_release(_self->mbuf);
	}
}

static void memory_dealloc(KafObject* _self) { // 1139
	KafMemoryViewObject* self = (KafMemoryViewObject*)_self;
	KAFOBJECT_GC_UNTRACK(self);
	_memory_release(self);
	KAF_CLEAR(self->mbuf);
	if (self->weakRefList != nullptr)
		kafObject_clearWeakRefs((KafObject*)self);
	kafObject_gcDel(self);
}



static KafIntT memory_getBuf(KafObject* _self, KafBuffer* _view, KafIntT _flags) { // 1517
	KafMemoryViewObject* self = (KafMemoryViewObject*)_self;
	KafBuffer* base = &self->view;
	KafIntT baseflags = self->flags;

	//CHECK_RELEASED_INT(self);
	//CHECK_RESTRICTED_INT(self);

	*_view = *base;
	_view->obj = nullptr;

	if (REQ_WRITABLE(_flags) and base->readonly) {
		//kafErr_setString(_kafExcBufferError_,
		//	"memoryview: underlying buffer is not writable");
		return -1;
	}
	if (!REQ_FORMAT(_flags)) {
		_view->format = nullptr;
	}

	if (REQ_C_CONTIGUOUS(_flags) and !MV_C_CONTIGUOUS(baseflags)) {
		//kafErr_setString(_kafExcBufferError_,
		//	"memoryview: underlying buffer is not C-contiguous");
		return -1;
	}
	if (REQ_F_CONTIGUOUS(_flags) and !MV_F_CONTIGUOUS(baseflags)) {
		//kafErr_setString(_kafExcBufferError_,
		//	"memoryview: underlying buffer is not Fortran contiguous");
		return -1;
	}
	if (REQ_ANY_CONTIGUOUS(_flags) and !MV_ANY_CONTIGUOUS(baseflags)) {
		//kafErr_setString(_kafExcBufferError_,
		//	"memoryview: underlying buffer is not contiguous");
		return -1;
	}
	if (!REQ_INDIRECT(_flags) and (baseflags & KAF_MEMORYVIEW_PIL)) {
		//kafErr_setString(_kafExcBufferError_,
		//	"memoryview: underlying buffer requires suboffsets");
		return -1;
	}
	if (!REQ_STRIDES(_flags)) {
		if (!MV_C_CONTIGUOUS(baseflags)) {
			//kafErr_setString(_kafExcBufferError_,
			//	"memoryview: underlying buffer is not C-contiguous");
			return -1;
		}
		_view->strides = nullptr;
	}
	if (!REQ_SHAPE(_flags)) {
		if (_view->format != nullptr) {
			//kafErr_format(_kafExcBufferError_,
			//	"memoryview: cannot cast to unsigned bytes if the format flag "
			//	"is present");
			return -1;
		}
		_view->nDim = 1;
		_view->shape = nullptr;
	}


	_view->obj = KAF_NEWREF(self);
	self->exports++;

	return 0;
}

static void memory_releaseBuf(KafObject* _self, KafBuffer* _view) { // 1597
	KafMemoryViewObject* self = (KafMemoryViewObject*)_self;
	self->exports--;
	return;
}

static KafBufferProcs _memoryAsBuffer_ = { // 1607
	.getBuffer = memory_getBuf,
	.releaseBuffer = memory_releaseBuf,
};




























KafTypeObject _kafMemoryViewType_ = { // 3403
	.objBase = KAFVAROBJECT_HEAD_INIT(&_kafTypeType_, 0),
	.name = "مشهد_ذاكرة",
	.basicSize = offsetof(KafMemoryViewObject, array),
	.itemSize = sizeof(KafSizeT),
	.dealloc = memory_dealloc,
	//.repr = memory_repr,
	//.asSequence = &_memoryAsSequence_,
	//.asMapping = &_memoryAsMapping_,
	//.hash = memory_hash,
	.getAttro = kafObject_genericGetAttr,
	.asBuffer = &_memoryAsBuffer_,
	.flags = KAF_TPFLAGS_DEFAULT | KAF_TPFLAGS_HAVE_GC |
	   KAF_TPFLAGS_SEQUENCE,
	//.traverse = memory_traverse,
	//.clear = memory_clear,  
	//.richCompare = memory_richcompare,
	.weakListOffset = offsetof(KafMemoryViewObject, weakRefList),
	//.iter = memory_iter,
	//.methods = _memoryMethods_,
	//.getSet = _memoryGetSetList_,
	//.new_ = memory_view,
};

