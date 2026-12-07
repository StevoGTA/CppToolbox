//----------------------------------------------------------------------------------------------------------------------
//	CTimer-Windows.cpp			©2021 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include "CTimer.h"

#undef Delete

#include <Windows.h>

#define Delete(x)	{ delete x; x = nil; }

#include "winrt\Microsoft.UI.Dispatching.h"
#include "winrt\Windows.Foundation.h"

using namespace winrt::Microsoft::UI::Dispatching;

//----------------------------------------------------------------------------------------------------------------------
// MARK: CTimer::Internals
class CTimer::Internals {
	public:
									Internals(CTimer& timer, UniversalTimeInterval interval, CTimer::Proc proc,
											void* userData, CTimer::Options options) :
										mTimer(timer), mInterval(interval), mProc(proc), mUserData(userData),
												mIsActive(new bool(true)),
												mDispatcherQueue(DispatcherQueue::GetForCurrentThread()),
												mDispatcherQueueTimer(
														(options & CTimer::kOptionsContinueThroughSleep) ?
																DispatcherQueueTimer(nullptr) :
																mDispatcherQueue.CreateTimer()),
												mTPTimer(
														(options & CTimer::kOptionsContinueThroughSleep) ?
																::CreateThreadpoolTimer(timerProc, this, nullptr) :
																nullptr)
										{
											// Check timer
											if (mDispatcherQueueTimer) {
												// Setup and start
												mDispatcherQueueTimer.Interval(
														std::chrono::duration_cast<winrt::Windows::Foundation::TimeSpan>(
																std::chrono::duration<double>(interval)));
												mDispatcherQueueTimer.IsRepeating(true);
												mDispatcherQueueTimer.Tick(
														[this](const DispatcherQueueTimer& dispatcherQueueTimer,
																const winrt::Windows::Foundation::IInspectable& args){
															// Call proc
															mProc(mTimer, mUserData);
														});
												mDispatcherQueueTimer.Start();
											} else
												// Start
												setTPTimer();
										}
									~Internals()
										{
											// No more procs
											*mIsActive = false;

											// Check timer
											if (mDispatcherQueueTimer)
												// Stop
												mDispatcherQueueTimer.Stop();
											else {
												// Cancel and wait for any pending callbacks
												::SetThreadpoolTimer(mTPTimer, NULL, 0, 0);
												::WaitForThreadpoolTimerCallbacks(mTPTimer, TRUE);

												// Close
												::CloseThreadpoolTimer(mTPTimer);
											}
										}

				void				setTPTimer()
										{
											// Setup
											FILETIME	currentFiletime;
											::GetSystemTimeAsFileTime(&currentFiletime);

											ULARGE_INTEGER	dueTimeULI;
											dueTimeULI.HighPart = currentFiletime.dwHighDateTime;
											dueTimeULI.LowPart = currentFiletime.dwLowDateTime;
											dueTimeULI.QuadPart += (ULONGLONG) (mInterval * 10.0 * 1000.0 * 1000.0);

											FILETIME	dueFiletime;
											dueFiletime.dwHighDateTime = dueTimeULI.HighPart;
											dueFiletime.dwLowDateTime = dueTimeULI.LowPart;

											// Set the timer
											::SetThreadpoolTimer(mTPTimer, &dueFiletime, 0, 0);
										}

		static	VOID	CALLBACK	timerProc(PTP_CALLBACK_INSTANCE callbackInstance, PVOID userData, PTP_TIMER timer)
										{
											// Setup
											Internals*	internals = (Internals*) userData;
											I<bool>		isActive = internals->mIsActive;

											// Call proc on the UI thread
											internals->mDispatcherQueue.TryEnqueue([internals, isActive](){
												// Check if still active
												if (*isActive)
													// Call proc
													internals->mProc(internals->mTimer, internals->mUserData);
											});

											// Set the next
											internals->setTPTimer();
										}

		CTimer&					mTimer;
		UniversalTimeInterval	mInterval;
		CTimer::Proc			mProc;
		void*					mUserData;

		I<bool>					mIsActive;
		DispatcherQueue			mDispatcherQueue;
		DispatcherQueueTimer	mDispatcherQueueTimer;
		TP_TIMER*				mTPTimer;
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
