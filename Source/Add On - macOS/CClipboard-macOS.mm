//----------------------------------------------------------------------------------------------------------------------
//	CClipboard-macOS.mm			©2026 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#import "CClipboard.h"

#import "CCoreFoundation.h"

#import <AppKit/AppKit.h>

//----------------------------------------------------------------------------------------------------------------------
// MARK: ClipboardOwner

@interface ClipboardOwner : NSObject <NSPasteboardTypeOwner>

// MARK: Properties

@property (nonatomic, assign)	CClipboard::ContentsReplacedProc	contentsReplacedProc;
@property (nonatomic, assign)	void*								userData;

@end

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - Local data

static	NSMutableSet<ClipboardOwner*>*	sClipboardOwners = [NSMutableSet set];

static	SError							sUnableToSetDataError(CString(OSSTR("CClipboard")), 1,
												CString(OSSTR("Unable to set clipboard data")));

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - ClipboardOwner

@implementation ClipboardOwner

// MARK: NSPasteboardTypeOwner methods

//----------------------------------------------------------------------------------------------------------------------
- (void) pasteboard:(NSPasteboard*) pasteboard provideDataForType:(NSPasteboardType) type
{
}

//----------------------------------------------------------------------------------------------------------------------
- (void) pasteboardChangedOwner:(NSPasteboard*) pasteboard
{
	// Check if have proc
	if (self.contentsReplacedProc != nil)
		// Call proc
		self.contentsReplacedProc(self.userData);

	// No longer needed
	[sClipboardOwners removeObject:self];
}

@end

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CClipboard

// MARK: Class methods

//----------------------------------------------------------------------------------------------------------------------
OV<SError> CClipboard::set(const CString& type, const CData& data, ContentsReplacedProc contentsReplacedProc,
		void* userData)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	NSPasteboard*		pasteboard = NSPasteboard.generalPasteboard;
	NSString*			typeString = (__bridge NSString*) type.getOSString();
	ClipboardOwner*		owner = [[ClipboardOwner alloc] init];

	// Set
	[pasteboard declareTypes:@[typeString] owner:owner];

	// Add owner
	[sClipboardOwners addObject:owner];

	// Set the data
	if (![pasteboard setData:(__bridge NSData*) *CCoreFoundation::dataRefFrom(data) forType:typeString])
		// Error
		return OV<SError>(sUnableToSetDataError);

	// Store proc
	owner.contentsReplacedProc = contentsReplacedProc;
	owner.userData = userData;

	return OV<SError>();
}

//----------------------------------------------------------------------------------------------------------------------
OV<CData> CClipboard::getData(const CString& type)
//----------------------------------------------------------------------------------------------------------------------
{
	// Get data
	NSData*	data = [NSPasteboard.generalPasteboard dataForType:(__bridge NSString*) type.getOSString()];

	return (data != nil) ? OV<CData>(CCoreFoundation::dataFrom((__bridge CFDataRef) data)) : OV<CData>();
}
