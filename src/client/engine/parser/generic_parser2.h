// Filename:-	generic_parser2.h
//
// CGenericParser2 object model (same-module Mac symbols CTextPool, CGPObject,
// CGPValue, CGPGroup, CGenericParser2).  Field offsets are proved by the
// CPrimitiveTemplate parsers in CoDUOMP.exe 0x004ad550..0x004aeb44: name
// +0x00, next +0x04, a value's list +0x10, a group's pairs +0x10 and
// sub-groups +0x1c.  The inline accessors' out-of-line copies are retained at
// 0x004aac40..0x004aac73 (first used by fx_template.cpp) and
// 0x004b2c60..0x004b2d53 (first used by the parser unit).
//
// The parser bodies are generic_parser.cpp, 0x004b2d60..0x004b3f4b, an LTCG
// C++ unit.

#ifndef CODUOMP_GENERIC_PARSER2_H
#define CODUOMP_GENERIC_PARSER2_H

#include <stddef.h>

#include "qcommon/q_memory.h"

#define MAX_GP_TOKEN_SIZE	1024
#define GP_TEXT_POOL_SIZE	10240

class CTextPool
{
private:
	char		*mPool;
	CTextPool	*mNext;
	int			mSize, mUsed;

public:
	CTextPool(int initSize = GP_TEXT_POOL_SIZE);
	~CTextPool(void);

	CTextPool	*GetNext(void) { return mNext; }
	void		SetNext(CTextPool *which) { mNext = which; }
	char		*GetPool(void) { return mPool; }
	int			GetUsed(void) { return mUsed; }

	char		*AllocText(char *text, bool addNULL = true, CTextPool **poolPtr = 0);

	// 0x004b2c80 / 0x004b2cb0: an inlined Z_Malloc (malloc, Sys_OutOfMemory,
	// Com_Memset) and Z_Free.  Declared after the accessors: retail emits
	// GetNext and SetNext (0x004b2c60, 0x004b2c70) before them.
	void *operator new(size_t size) { return Z_MallocInternal(size); }
	void operator delete(void *ptr) { Z_FreeInternal(ptr); }
};

void CleanTextPool(CTextPool *pool);

class CGPObject
{
protected:
	const char	*mName;
	CGPObject	*mNext, *mInOrderNext, *mInOrderPrevious;

public:
	CGPObject(const char *initName);

	const char	*GetName(void) { return mName; }

	CGPObject	*GetNext(void) { return mNext; }
	void		SetNext(CGPObject *which) { mNext = which; }
	CGPObject	*GetInOrderNext(void) { return mInOrderNext; }
	void		SetInOrderNext(CGPObject *which) { mInOrderNext = which; }
	CGPObject	*GetInOrderPrevious(void) { return mInOrderPrevious; }
	void		SetInOrderPrevious(CGPObject *which) { mInOrderPrevious = which; }

	bool		WriteText(CTextPool **textPool, const char *text);

	// 0x004b2d00 / 0x004b2d30, after the accessors (0x004b2cc0..0x004b2cf0).
	void *operator new(size_t size) { return Z_MallocInternal(size); }
	void operator delete(void *ptr) { Z_FreeInternal(ptr); }
};

class CGPValue : public CGPObject
{
private:
	CGPObject	*mList;

public:
	CGPValue(const char *initName, const char *initValue = 0);
	~CGPValue(void);

	CGPValue	*GetNext(void) { return (CGPValue *)mNext; }

	CGPValue	*Duplicate(CTextPool **textPool = 0);

	bool		IsList(void);
	const char	*GetTopValue(void);
	CGPObject	*GetList(void) { return mList; }
	void		AddValue(const char *newValue, CTextPool **textPool = 0);

	bool		Parse(char **dataPtr, CTextPool **textPool);

	bool		Write(CTextPool **textPool, int depth);
};

class CGPGroup : public CGPObject
{
private:
	CGPValue	*mPairs, *mInOrderPairs;
	CGPValue	*mCurrentPair;
	CGPGroup	*mSubGroups, *mInOrderSubGroups;
	CGPGroup	*mCurrentSubGroup;
	CGPGroup	*mParent;
	bool		mWriteable;

	void	SortObject(CGPObject *object, CGPObject **unsortedList, CGPObject **sortedList,
					   CGPObject **lastObject);

public:
	CGPGroup(const char *initName = "Top Level", CGPGroup *initParent = 0);
	~CGPGroup(void);

	CGPGroup	*GetParent(void) { return mParent; }
	CGPGroup	*GetNext(void) { return (CGPGroup *)mNext; }
	int			GetNumSubGroups(void);
	int			GetNumPairs(void);

	void		Clean(void);
	CGPGroup	*Duplicate(CTextPool **textPool = 0, CGPGroup *initParent = 0);

	void		SetWriteable(const bool writeable) { mWriteable = writeable; }
	CGPValue	*GetPairs(void) { return mPairs; }
	CGPValue	*GetInOrderPairs(void) { return mInOrderPairs; }
	CGPGroup	*GetSubGroups(void) { return mSubGroups; }
	CGPGroup	*GetInOrderSubGroups(void) { return mInOrderSubGroups; }

	CGPValue	*AddPair(const char *name, const char *value, CTextPool **textPool = 0);
	void		AddPair(CGPValue *NewPair);
	CGPGroup	*AddGroup(const char *name, CTextPool **textPool = 0);
	void		AddGroup(CGPGroup *NewGroup);
	CGPGroup	*FindSubGroup(const char *name);
	bool		Parse(char **dataPtr, CTextPool **textPool);
	bool		Write(CTextPool **textPool, int depth);

	CGPValue	*FindPair(const char *key);
	const char	*FindPairValue(const char *key, const char *defaultVal = 0);
};

// CGenericParser2: 0x38 bytes.  CFxScheduler::RegisterEffect 0x004a672c
// inlines both constructors ("Top Level" at +0x00, the group's pointers,
// its bool at +0x2c, mTextPool +0x30, mWriteable +0x34) and calls Parse
// 0x004b3de0 and the destructor 0x004b3d90.
class CGenericParser2
{
private:
	CGPGroup		mTopLevel;
	CTextPool		*mTextPool;
	bool			mWriteable;

public:
	CGenericParser2(void);
	~CGenericParser2(void);

	void			SetWriteable(const bool writeable) { mWriteable = writeable; }
	CGPGroup		*GetBaseParseGroup(void) { return &mTopLevel; }

	bool			Parse(char **dataPtr, bool cleanFirst = true, bool writeable = false);
	void			Clean(void);

	bool			Write(CTextPool *textPool);
};


#endif
