//----------------------------------------------------------------------------------------------------------------------
//	CBits.cpp			©2020 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include "CBits.h"

#include "CDictionary.h"
#include "CReferenceCountable.h"

//----------------------------------------------------------------------------------------------------------------------
// MARK: CBits::Internals

class CBits::Internals : public TCopyOnWriteReferenceCountable<Internals> {
	public:
				Internals(UInt32 count, bool initialValue) :
					TCopyOnWriteReferenceCountable(), mUsed(count)
					{
						// Setup
						UInt32	bytes = (count + 7) / 8;
						mAvailable = bytes * 8;
						mStorage = (UInt8*) ::calloc(bytes, 1);

						// Check initial value
						if (initialValue) {
							// Set all bits
							::memset(mStorage, 0xFF, mUsed / 8);
							if ((mUsed % 8) > 0)
								// Set remaining bits
								mStorage[mUsed / 8] = (UInt8) ((1 << (mUsed % 8)) - 1);
						}
					}
				Internals(UInt32 count, const CData& data) :
					TCopyOnWriteReferenceCountable(), mUsed(count)
					{
						// Setup
						mAvailable = (UInt32) data.getByteCount() * 8;
						mStorage = (UInt8*) ::malloc(mAvailable);
						data.copyBytes(mStorage);
					}
				Internals(const Internals& other) :
					TCopyOnWriteReferenceCountable(), mStorage((UInt8*) ::malloc(other.mAvailable / 8)),
							mAvailable(other.mAvailable), mUsed(other.mUsed)
					{
						// Copy storage
						::memcpy(mStorage, other.mStorage, mAvailable / 8);
					}
				~Internals()
					{
						free(mStorage);
					}

		void	prepareForIndex(UInt32 index)
					{
						// Update storage if necessary
						if (index >= mAvailable) {
							// Resize
							UInt32	bytes = (index + 8) / 8;
							mStorage = (UInt8*) ::realloc(mStorage, bytes);
							::memset(mStorage + mAvailable / 8, 0, bytes - mAvailable / 8);
							mAvailable = bytes * 8;
						}

						// Update used
						if (index >= mUsed)
							mUsed = index + 1;
					}
		void	set(UInt32 index, bool value)
					{
						// Setup
						prepareForIndex(index);

						UInt32	byteIndex = index / 8;
						UInt32	bitIndex = index % 8;

						if (value)
							// Set
							mStorage[byteIndex] |= 1 << bitIndex;
						else
							// Clear
							mStorage[byteIndex] &= ~(1 << bitIndex);
					}
		void	toggle(UInt32 index)
					{
						// Setup
						prepareForIndex(index);

						// Toggle
						mStorage[index / 8] ^= 1 << (index % 8);
					}

		UInt8*	mStorage;
		UInt32	mAvailable;
		UInt32	mUsed;
};

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CBits

// MARK: Lifecycle methods

//----------------------------------------------------------------------------------------------------------------------
CBits::CBits(UInt32 count, bool initialValue)
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals = new Internals(count, initialValue);
}

//----------------------------------------------------------------------------------------------------------------------
CBits::CBits(const CDictionary& storageInfo)
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals =
			new Internals(storageInfo.getUInt32(CString(OSSTR("used"))),
					CData::fromBase64String(storageInfo.getString(CString(OSSTR("data")))));
}

//----------------------------------------------------------------------------------------------------------------------
CBits::CBits(const CBits& other)
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals = other.mInternals->addReference();
}

//----------------------------------------------------------------------------------------------------------------------
CBits::~CBits()
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals->removeReference();
}

// MARK: Instance methods

//----------------------------------------------------------------------------------------------------------------------
UInt32 CBits::getCount() const
//----------------------------------------------------------------------------------------------------------------------
{
	return mInternals->mUsed;
}

//----------------------------------------------------------------------------------------------------------------------
UInt32 CBits::getSetCount() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Count
	UInt32	count = 0;
	for (UInt32 i = 0; i < mInternals->mUsed; i++)
		// Add
		count += get(i) ? 1 : 0;

	return count;
}

//----------------------------------------------------------------------------------------------------------------------
bool CBits::get(UInt32 index) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Check if beyond what has been allocated
	if (index < mInternals->mAvailable) {
		// Setup
		UInt32	byteIndex = index / 8;
		UInt32	bitIndex = index % 8;

		return mInternals->mStorage[byteIndex] & (1 << bitIndex);
	} else
		// Beyond what has been allocatied
		return false;
}

//----------------------------------------------------------------------------------------------------------------------
bool CBits::intersects(const CBits& other) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Check bits
	for (UInt32 i = 0; i < mInternals->mUsed; i++) {
		// Check if set in both
		if (get(i) && other.get(i))
			// Set in both
			return true;
	}

	return false;
}

//----------------------------------------------------------------------------------------------------------------------
CBits& CBits::set(UInt32 index, bool value)
//----------------------------------------------------------------------------------------------------------------------
{
	// Prepare for write
	Internals::prepareForWrite(&mInternals);

	// Set
	mInternals->set(index, value);

	return *this;
}

//----------------------------------------------------------------------------------------------------------------------
CBits& CBits::toggle(UInt32 index)
//----------------------------------------------------------------------------------------------------------------------
{
	// Prepare for write
	Internals::prepareForWrite(&mInternals);

	// Toggle
	mInternals->toggle(index);

	return *this;
}

//----------------------------------------------------------------------------------------------------------------------
CBits& CBits::setAll(bool value)
//----------------------------------------------------------------------------------------------------------------------
{
	// Prepare for write
	Internals::prepareForWrite(&mInternals);

	// Set whole bytes
	::memset(mInternals->mStorage, value ? 0xFF : 0x00, mInternals->mUsed / 8);

	// Set remaining bits
	if ((mInternals->mUsed % 8) > 0)
		// Set
		mInternals->mStorage[mInternals->mUsed / 8] = value ? (UInt8) ((1 << (mInternals->mUsed % 8)) - 1) : 0;

	return *this;
}

//----------------------------------------------------------------------------------------------------------------------
CBits CBits::inverting() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	CBits	bits(*this);
	Internals::prepareForWrite(&bits.mInternals);

	// Invert whole bytes
	for (UInt32 i = 0; i < bits.mInternals->mUsed / 8; i++)
		// Invert
		bits.mInternals->mStorage[i] = ~bits.mInternals->mStorage[i];

	// Invert remaining bits
	if ((bits.mInternals->mUsed % 8) > 0)
		// Invert
		bits.mInternals->mStorage[bits.mInternals->mUsed / 8] ^= (UInt8) ((1 << (bits.mInternals->mUsed % 8)) - 1);

	return bits;
}

//----------------------------------------------------------------------------------------------------------------------
CDictionary CBits::getStorageInfo() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Compose Storage info
	CDictionary	storageInfo;
	storageInfo.set(CString(OSSTR("data")),
			CData(mInternals->mStorage, mInternals->mAvailable / 8, false).getBase64String());
	storageInfo.set(CString(OSSTR("used")), mInternals->mUsed);

	return storageInfo;
}

//----------------------------------------------------------------------------------------------------------------------
CBits& CBits::operator=(const CBits& other)
//----------------------------------------------------------------------------------------------------------------------
{
	// Update
	mInternals->removeReference();
	mInternals = other.mInternals->addReference();

	return *this;
}

//----------------------------------------------------------------------------------------------------------------------
bool CBits::operator==(const CBits& other) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Check count
	if (mInternals->mUsed != other.mInternals->mUsed)
		// Different count
		return false;

	// Check whole bytes
	UInt32	byteCount = mInternals->mUsed / 8;
	if (::memcmp(mInternals->mStorage, other.mInternals->mStorage, byteCount) != 0)
		// Different
		return false;

	// Check remaining bits
	UInt8	mask = (UInt8) ((1 << (mInternals->mUsed % 8)) - 1);

	return (mask == 0) ||
			((mInternals->mStorage[byteCount] & mask) == (other.mInternals->mStorage[byteCount] & mask));
}
