//----------------------------------------------------------------------------------------------------------------------
//	CTimer-Apple.mm			©2021 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#import "CTimer.h"

#import <Foundation/Foundation.h>

//----------------------------------------------------------------------------------------------------------------------
// MARK: CTimer::Internals

class CTimer::Internals {
	public:
		Internals(CTimer& timer, UniversalTimeInterval interval, CTimer::Proc proc, void* userData,
				CTimer::Options options) :
			mDispatchSourceTimer(dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, dispatch_get_main_queue()))
			{
				// Setup
				int64_t	intervalNanoseconds = (int64_t) (interval * NSEC_PER_SEC);
				dispatch_source_set_timer(mDispatchSourceTimer,
						(options & CTimer::kOptionsContinueThroughSleep) ?
								dispatch_walltime(NULL, intervalNanoseconds) :
								dispatch_time(DISPATCH_TIME_NOW, intervalNanoseconds),
						(uint64_t) intervalNanoseconds, 0);
				dispatch_source_set_event_handler(mDispatchSourceTimer, ^{ proc(timer, userData); });

				// Start
				dispatch_resume(mDispatchSourceTimer);
			}
		~Internals()
			{
				// Stop
				dispatch_source_cancel(mDispatchSourceTimer);
			}

		dispatch_source_t	mDispatchSourceTimer;
};

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CTimer

// MARK: Lifecycle methods

//----------------------------------------------------------------------------------------------------------------------
CTimer::CTimer(UniversalTimeInterval interval, Proc proc, void* userData, Options options)
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals = new Internals(*this, interval, proc, userData, options);
}

//----------------------------------------------------------------------------------------------------------------------
CTimer::~CTimer()
//----------------------------------------------------------------------------------------------------------------------
{
	// Cleanup
	Delete(mInternals);
}
