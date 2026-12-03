//----------------------------------------------------------------------------------------------------------------------
//	CHTTPTransport-Windows-WinRT.cpp			©2026 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include "CHTTPTransport.h"

#include "SError-Windows-WinRT.h"

#undef Delete

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.System.Threading.h>
#include <winrt/Windows.Web.Http.h>
#include <winrt/Windows.Web.Http.Filters.h>
#include <winrt/Windows.Web.Http.Headers.h>

#define Delete(x)	{ delete x; x = nil; }

#include <memory>
#include <mutex>

using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Storage::Streams;
using namespace winrt::Windows::System::Threading;
using namespace winrt::Windows::Web::Http;
using namespace winrt::Windows::Web::Http::Filters;

using SendOperation = IAsyncOperationWithProgress<HttpResponseMessage, HttpProgress>;

//----------------------------------------------------------------------------------------------------------------------
// MARK: Local data

static	const	CString	sErrorDomain(OSSTR("CHTTPTransport"));
static	const	SError	sTimedOutError(sErrorDomain, 1, CString(OSSTR("Timed out")));

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CHTTPTransport::Internals

class CHTTPTransport::Internals {
	public:
		struct SendInfo {
			public:
						SendInfo() : mSendOperation(nullptr), mDidTimeOut(false) {}

				void	cancel(bool didTimeOut)
							{
								// Setup
								SendOperation	sendOperation(nullptr);

								// Perform under lock
								{
									std::lock_guard<std::mutex>	lockGuard(mMutex);
									sendOperation = mSendOperation;
									if (sendOperation != nullptr)
										// Still sending
										mDidTimeOut = didTimeOut;
								}

								// Check if still sending
								if (sendOperation != nullptr)
									// Cancel
									sendOperation.Cancel();
							}
				bool	finish()
							{
								// Setup
								std::lock_guard<std::mutex>	lockGuard(mMutex);

								// No longer sending
								mSendOperation = nullptr;

								return mDidTimeOut;
							}

			public:
				std::mutex		mMutex;
				SendOperation	mSendOperation;
				bool			mDidTimeOut;
		};

	public:
		class Task : public CHTTPTransport::Task {
			public:
						Task(const std::shared_ptr<SendInfo>& sendInfo) : mSendInfo(sendInfo) {}

				void	cancel()
							{ mSendInfo->cancel(false); }

				std::shared_ptr<SendInfo>	mSendInfo;
		};

	public:
		Internals() : mHTTPClient(nullptr)
			{
				// Setup
				mHTTPBaseProtocolFilter.AllowUI(false);
				mHTTPClient = HttpClient(mHTTPBaseProtocolFilter);
			}

		HttpBaseProtocolFilter	mHTTPBaseProtocolFilter;
		HttpClient				mHTTPClient;
};

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CHTTPTransport

// MARK: Lifecycle methods

//----------------------------------------------------------------------------------------------------------------------
CHTTPTransport::CHTTPTransport()
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals = new Internals();
}

//----------------------------------------------------------------------------------------------------------------------
CHTTPTransport::~CHTTPTransport()
//----------------------------------------------------------------------------------------------------------------------
{
	Delete(mInternals);
}

// MARK: Instance methods

//----------------------------------------------------------------------------------------------------------------------
UInt32 CHTTPTransport::getMaximumConcurrentRequests() const
//----------------------------------------------------------------------------------------------------------------------
{
	return mInternals->mHTTPBaseProtocolFilter.MaxConnectionsPerServer();
}

//----------------------------------------------------------------------------------------------------------------------
I<CHTTPTransport::Task> CHTTPTransport::perform(const Request& request, CompletionProc completionProc, void* userData)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	std::shared_ptr<Internals::SendInfo>	sendInfo = std::make_shared<Internals::SendInfo>();

	HttpMethod	httpMethod(nullptr);
	switch (request.getMethod()) {
		case kMethodDelete:	httpMethod = HttpMethod(L"DELETE");	break;
		case kMethodGet:	httpMethod = HttpMethod(L"GET");	break;
		case kMethodHead:	httpMethod = HttpMethod(L"HEAD");	break;
		case kMethodPatch:	httpMethod = HttpMethod(L"PATCH");	break;
		case kMethodPost:	httpMethod = HttpMethod(L"POST");	break;
		case kMethodPut:	httpMethod = HttpMethod(L"PUT");	break;
		default:			httpMethod = HttpMethod(L"GET");	break;
	}

	HttpRequestMessage	httpRequestMessage(nullptr);
	try {
		// Compose
		httpRequestMessage = HttpRequestMessage(httpMethod, Uri(hstring(request.getURLString().getOSString())));
	} catch (const hresult_error& hresultError) {
		// Invalid URL
		completionProc(TVResult<SHTTPEndpointResponse>(SErrorFromHRESULTError(hresultError)), userData);

		return I<CHTTPTransport::Task>(new Internals::Task(sendInfo));
	}

	HttpBufferContent	httpBufferContent(nullptr);
	if (request.getBody().hasValue()) {
		// Setup body
		UInt32	byteCount = (UInt32) request.getBody()->getByteCount();
		Buffer	buffer(byteCount);
		request.getBody()->copyBytes(buffer.data());
		buffer.Length(byteCount);

		httpBufferContent = HttpBufferContent(buffer);
		httpRequestMessage.Content(httpBufferContent);
	}

	// Iterate headers
	TSet<CString>	headerKeys = request.getHeaders().getKeys();
	for (TSet<CString>::Iterator iterator = headerKeys.getIterator(); iterator; iterator++) {
		// Setup
		CString	lowercasedName = (*iterator).lowercased();
		hstring	name((*iterator).getOSString());
		hstring	value(request.getHeaders().getString(*iterator).getOSString());

		// Check header - those describing the body belong to the content
		if (lowercasedName == CString(OSSTR("content-length")))
			// Worked out from the body
			continue;
		else if (lowercasedName.hasPrefix(CString(OSSTR("content-"))) ||
				(lowercasedName == CString(OSSTR("expires"))) || (lowercasedName == CString(OSSTR("last-modified")))) {
			// Content header
			if (httpBufferContent != nullptr)
				// Add
				httpBufferContent.Headers().TryAppendWithoutValidation(name, value);
		} else
			// Request header
			httpRequestMessage.Headers().TryAppendWithoutValidation(name, value);
	}

	// Initiate the request
	SendOperation	sendOperation = mInternals->mHTTPClient.SendRequestAsync(httpRequestMessage);
	sendInfo->mSendOperation = sendOperation;

	// Setup the timeout timer
	ThreadPoolTimer	timeoutTimer =
							ThreadPoolTimer::CreateTimer(
									[sendInfo](const ThreadPoolTimer& timer){ sendInfo->cancel(true); },
									std::chrono::duration_cast<TimeSpan>(
											std::chrono::duration<double>(request.getTimeoutInterval())));

	// Store the completed handler, which may be called right away in the case of some errors and failures
	sendOperation.Completed(
			[sendInfo, timeoutTimer, completionProc, userData](const SendOperation& operation,
					AsyncStatus asyncStatus){
				// Cleanup
				timeoutTimer.Cancel();
				bool	didTimeOut = sendInfo->finish();

				// Catch errors
				try {
					// Get response
					HttpResponseMessage	httpResponseMessage = operation.GetResults();

					CDictionary	headers;
					for (const auto& header : httpResponseMessage.Headers())
						// Add header
						headers.set(CString(header.Key().data()), CString(header.Value().data()));

					IHttpContent	httpContent = httpResponseMessage.Content();
					if (httpContent != nullptr) {
						// Add content headers
						for (const auto& header : httpContent.Headers())
							// Add header
							headers.set(CString(header.Key().data()), CString(header.Value().data()));

						// Read body
						SHTTPEndpointStatus	status((UInt32) httpResponseMessage.StatusCode());
						httpContent.ReadAsBufferAsync().Completed(
								[status, headers, completionProc, userData](
										const IAsyncOperationWithProgress<IBuffer, uint64_t>& readOperation,
										AsyncStatus readAsyncStatus){
									// Catch errors
									try {
										// Get body
										IBuffer	buffer = readOperation.GetResults();

										// Call proc
										completionProc(
												TVResult<SHTTPEndpointResponse>(
														SHTTPEndpointResponse(status, headers,
																OV<CData>(CData(buffer.data(), buffer.Length())))),
												userData);
									} catch (const hresult_error& hresultError) {
										// Call proc
										completionProc(
												TVResult<SHTTPEndpointResponse>(SErrorFromHRESULTError(hresultError)),
												userData);
									}
								});
					} else
						// Call proc
						completionProc(
								TVResult<SHTTPEndpointResponse>(
										SHTTPEndpointResponse(
												SHTTPEndpointStatus((UInt32) httpResponseMessage.StatusCode()), headers,
												OV<CData>())),
								userData);
				} catch (const hresult_error& hresultError) {
					// Call proc
					completionProc(
							TVResult<SHTTPEndpointResponse>(
									didTimeOut ? sTimedOutError : SErrorFromHRESULTError(hresultError)),
							userData);
				}
			});

	return I<CHTTPTransport::Task>(new Internals::Task(sendInfo));
}
