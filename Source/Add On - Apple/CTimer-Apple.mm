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
			mRunLoopTimer(nil), mDispatchSourceTimer(nil)
			{
				// Check options
				if ((options & CTimer::kOptionsContinueThroughSleep) == 0) {
					// Setup run loop timer
					mRunLoopTimer =
							::CFRunLoopTimerCreateWithHandler(kCFAllocatorDefault,
									::CFAbsoluteTimeGetCurrent() + interval, interval, 0, 0,
									^(CFRunLoopTimerRef runLoopTimer){ proc(timer, userData); });
					::CFRunLoopAddTimer(::CFRunLoopGetMain(), mRunLoopTimer, kCFRunLoopCommonModes);
				} else {
					// Setup dispatch source timer
					int64_t	intervalNanoseconds = (int64_t) (interval * NSEC_PER_SEC);
					mDispatchSourceTimer =
							dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, dispatch_get_main_queue());
					dispatch_source_set_timer(mDispatchSourceTimer, dispatch_walltime(NULL, intervalNanoseconds),
							(uint64_t) intervalNanoseconds, 0);
					dispatch_source_set_event_handler(mDispatchSourceTimer, ^{ proc(timer, userData); });
					dispatch_resume(mDispatchSourceTimer);
				}
			}
		~Internals()
			{
				// Check run loop timer
				if (mRunLoopTimer != nil) {
					// Stop
					::CFRunLoopTimerInvalidate(mRunLoopTimer);
					::CFRelease(mRunLoopTimer);
				}

				// Check dispatch source timer
				if (mDispatchSourceTimer != nil)
					// Stop
					dispatch_source_cancel(mDispatchSourceTimer);
			}

		CFRunLoopTimerRef	mRunLoopTimer;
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
