//----------------------------------------------------------------------------------------------------------------------
//	CTimer.h			©2021 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#pragma once

#include "TimeAndDate.h"

//----------------------------------------------------------------------------------------------------------------------
// MARK: CTimer

class CTimer {
	// Procs
	public:
		typedef	void	(*Proc)(CTimer& timer, void* userData);

	// Options:
	public:
		enum Options {
			kOptionsNone					= 0,
			kOptionsContinueThroughSleep	= 1 << 0,
		};

	// Classes
	private:
		class Internals;

	// Methods
	public:
		// Lifecycle methods
		CTimer(UniversalTimeInterval interval, Proc proc, void* userData, Options options = kOptionsNone);
		~CTimer();

	// Properties
	private:
		Internals*	mInternals;
};
