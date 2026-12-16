//----------------------------------------------------------------------------------------------------------------------
//	CBits.h			©2020 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#pragma once

#include "PlatformDefinitions.h"

//----------------------------------------------------------------------------------------------------------------------
// MARK: CBits

class CDictionary;

class CBits {
	// Classes
	private:
		class Internals;

	// Methods
	public:
								// Lifecycle methods
		explicit				CBits(UInt32 count = 8, bool initialValue = false);
		explicit				CBits(const CDictionary& storageInfo);
								CBits(const CBits& other);
								~CBits();

								// Instance methods
					UInt32		getCount() const;
					UInt32		getSetCount() const;

					bool		get(UInt32 index) const;
					CBits&		set(UInt32 index, bool value = true);
					bool		intersects(const CBits& other) const;

					CBits&		clear(UInt32 index)
									{ return set(index, false); }
					CBits&		toggle(UInt32 index);
					CBits&		setAll(bool value = true);
					CBits		inverting() const;

					CDictionary	getStorageInfo() const;

					CBits&		operator=(const CBits& other);
					bool		operator==(const CBits& other) const;
					bool		operator[](UInt32 index)
									{ return get(index); }

	// Properties
	private:
		Internals*	mInternals;
};
