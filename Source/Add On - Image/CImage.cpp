//----------------------------------------------------------------------------------------------------------------------
//	CImage.cpp			©2019 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include "CImage.h"

#include "CppToolboxAssert.h"
#include "CReferenceCountable.h"

// See https://libjpeg-turbo.org
#include "jpeglib.h"
#include "jerror.h"

// See http://www.libpng.org/pub/png/libpng.html
// See https://sourceforge.net/projects/libpng/files/
#include "png.h"

// See https://github.com/andrechen/yuv2rgb

//----------------------------------------------------------------------------------------------------------------------
// MARK: Local data

struct SJPEGErrorInfo : public jpeg_error_mgr {
	// Properties
	jmp_buf	mSetjmpBuffer;
	char	mErrorMessage[JMSG_LENGTH_MAX];
};

// JPEG encode output is accumulated into a growing CData via a fixed-size scratch window that libjpeg writes into.
//	Because the CData is owned by a function-local in sEncodeJPEGData, it is released deterministically on the setjmp
//	error path (e.g. out of memory) without any manual cleanup.
struct SJPEGDataDestination {
	// Properties
	jpeg_destination_mgr	mManager;	// Must be first - libjpeg casts j_compress_ptr->dest to/from this
	CData*					mData;
	JOCTET					mBuffer[16 * 1024];
};

static	CString	sErrorDomain(OSSTR("CImage"));
static	SError	sErrorUnknownType(sErrorDomain, 1, CString(OSSTR("Unknown type")));
static	SError	sErrorMissingSize(sErrorDomain, 2, CString(OSSTR("Missing size")));
static	SError	sErrorUnableToDecode(sErrorDomain, 3, CString(OSSTR("Unable to decode")));
static	SError	sErrorUnableToEncode(sErrorDomain, 4, CString(OSSTR("Unable to encode")));

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - Local proc declarations

static	TVResult<CBitmap>	sDecodeBMPData(const CData& data);

static	TVResult<CBitmap>	sDecodeJPEGData(const CData& data);
static	TVResult<CData>		sEncodeJPEGData(const CBitmap& bitmap);
static	void				sJPEGDestinationInit(j_compress_ptr jpegInfoPtr);
static	boolean				sJPEGDestinationEmptyBuffer(j_compress_ptr jpegInfoPtr);
static	void				sJPEGDestinationTerminate(j_compress_ptr jpegInfoPtr);
static	void				sJPEGSourceInit(j_decompress_ptr jpegInfoPtr);
static	void				sJPEGSourceTerminate(j_decompress_ptr jpegInfoPtr);
static	boolean				sJPEGFillInputBuffer(j_decompress_ptr jpegInfoPtr);
static	void				sJPEGSkipInputData(j_decompress_ptr jpegInfoPtr, long byteCount);
static	void				sJPEGErrorExit(j_common_ptr jpegInfoPtr);

static	void				sDecodeNV12Data(const CData& data, const S2DSizeS32& size, CBitmap& bitmap,
									const S2DRectS32& rect);

static	TVResult<CBitmap>	sDecodePNGData(const CData& data);
static	TVResult<CData>		sEncodePNGData(const CBitmap& bitmap);

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CImage::Internals

class CImage::Internals : public TReferenceCountableAutoDelete<Internals> {
	public:
		Internals(const CData& data, const OV<CImage::Type>& type, const OV<S2DSizeS32>& size) :
			TReferenceCountableAutoDelete(),
					mData(data), mType(type), mSize(size)
			{}

		CData				mData;
		OV<CImage::Type>	mType;
		OV<S2DSizeS32>		mSize;
};

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CImage

// MARK: Lifecycle methods

//----------------------------------------------------------------------------------------------------------------------
CImage::CImage(const CData& data, const OV<Type>& type, const OV<S2DSizeS32>& size)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	mInternals = new Internals(data, type, size);
}

//----------------------------------------------------------------------------------------------------------------------
CImage::CImage(const CImage& other)
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals = other.mInternals->addReference();
}

//----------------------------------------------------------------------------------------------------------------------
CImage::~CImage()
//----------------------------------------------------------------------------------------------------------------------
{
	mInternals->removeReference();
}

// MARK: Instance methods

//----------------------------------------------------------------------------------------------------------------------
TVResult<CBitmap> CImage::getBitmap() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup/Validate image type
	if (!mInternals->mType.hasValue())
		// Determine from data
		mInternals->mType = getTypeFromData(mInternals->mData);
	if (!mInternals->mType.hasValue())
		// Unknown type
		return TVResult<CBitmap>(sErrorUnknownType);

	// Check image type
	switch (*mInternals->mType) {
		case kTypeBMP:
			// BMP
			return sDecodeBMPData(mInternals->mData);

		case kTypeJPEG:
			// JPEG
			return sDecodeJPEGData(mInternals->mData);

		case kTypePNG:
			// PNG
			return sDecodePNGData(mInternals->mData);

		case kTypeNV12: {
			// NV12
			if (!mInternals->mSize.hasValue())
				// Missing size
				return TVResult<CBitmap>(sErrorMissingSize);
			else if (((*mInternals->mSize).mWidth < 2) || (((*mInternals->mSize).mWidth & 1) != 0) ||
					((*mInternals->mSize).mHeight < 2) || (((*mInternals->mSize).mHeight & 1) != 0))
				// Width and height must be 2 or greater and even
				return TVResult<CBitmap>(sErrorUnableToDecode);

			// Setup
			CBitmap	bitmap(*mInternals->mSize, CBitmap::kFormatRGB888);

			// Decode
			sDecodeNV12Data(mInternals->mData, *mInternals->mSize, bitmap,
					S2DRectS32(0, 0, (*mInternals->mSize).mWidth, (*mInternals->mSize).mHeight));

			return TVResult<CBitmap>(bitmap);
		}

#if defined(TARGET_OS_WINDOWS)
		default:
			// Just to make compiler happy.  Will never get here.
			return TVResult<CBitmap>(CBitmap());
#endif
	}
}

//----------------------------------------------------------------------------------------------------------------------
OV<SError> CImage::decodeInto(CBitmap& bitmap, const S2DRectS32& rect) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup/Validate image type
	if (!mInternals->mType.hasValue())
		// Determine from data
		mInternals->mType = getTypeFromData(mInternals->mData);
	if (!mInternals->mType.hasValue())
		// Unknown type
		return OV<SError>(sErrorUnknownType);

	// Check image type
	switch (*mInternals->mType) {
		case kTypeBMP:
			// BMP
			AssertFailUnimplemented();

			return OV<SError>(sErrorUnableToDecode);

		case kTypeJPEG:
			// JPEG
			AssertFailUnimplemented();

			return OV<SError>(sErrorUnableToDecode);

		case kTypePNG:
			// PNG
			AssertFailUnimplemented();

			return OV<SError>(sErrorUnableToDecode);

		case kTypeNV12:
			// NV12
			AssertFailIf(!mInternals->mSize.hasValue())
			AssertFailIf((rect.getMaxX() > (*mInternals->mSize).mWidth) ||
					(rect.getMaxY() > (*mInternals->mSize).mHeight))

			// Decode
			sDecodeNV12Data(mInternals->mData, *mInternals->mSize, bitmap, rect);

			return OV<SError>();

#if defined(TARGET_OS_WINDOWS)
		default:
			// Just to make compiler happy.  Will never get here.
			return OV<SError>();
#endif
	}
}

//----------------------------------------------------------------------------------------------------------------------
CImage& CImage::operator=(const CImage& other)
//----------------------------------------------------------------------------------------------------------------------
{
	// Check if assignment to self
	if (this == &other)
		return *this;

	// Remove reference to ourselves
	mInternals->removeReference();

	// Add reference to other
	mInternals = other.mInternals->addReference();

	return *this;
}

// MARK: Class methods

//----------------------------------------------------------------------------------------------------------------------
OV<CImage::Type> CImage::getTypeFromResourceName(const CString& resourceName)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	CString	resourceNameUse = resourceName.lowercased();

	// Check name
	if (resourceNameUse.hasSuffix(CString(OSSTR("bmp"))) ||
			resourceNameUse.hasSuffix(CString(OSSTR("dib"))))
		// BMP
		return OV<Type>(kTypeBMP);
	else if (resourceNameUse.hasSuffix(CString(OSSTR("jpg"))) ||
			resourceNameUse.hasSuffix(CString(OSSTR("jpeg"))) ||
			resourceNameUse.hasSuffix(CString(OSSTR("jpe"))) ||
			resourceNameUse.hasSuffix(CString(OSSTR("jif"))) ||
			resourceNameUse.hasSuffix(CString(OSSTR("jfif"))) ||
			resourceNameUse.hasSuffix(CString(OSSTR("jfi"))))
		// JPEG
		return OV<Type>(kTypeJPEG);
	else if (resourceNameUse.hasSuffix(CString(OSSTR("png"))))
		// PNG
		return OV<Type>(kTypePNG);
	else
		// Unknown
		return OV<Type>();
}

//----------------------------------------------------------------------------------------------------------------------
OV<CImage::Type> CImage::getTypeFromMIMEType(const CString& MIMEType)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	CString	MIMETypeUse = MIMEType.lowercased();
	if (!MIMETypeUse.hasPrefix(CString(OSSTR("image/"))))
		MIMETypeUse = CString(OSSTR("image/")) + MIMETypeUse;

	// Check MIME type
	if ((MIMETypeUse == CString(OSSTR("image/bmp"))) || (MIMETypeUse == CString(OSSTR("image/x-ms-bmp"))))
		// BMP
		return OV<Type>(kTypeBMP);
	else if ((MIMETypeUse == CString(OSSTR("image/jpeg"))) || (MIMETypeUse == CString(OSSTR("image/jpg"))))
		// JPEG
		return OV<Type>(kTypeJPEG);
	else if (MIMETypeUse == CString(OSSTR("image/png")))
		// PNG
		return OV<Type>(kTypePNG);
	else
		// Unknown
		return OV<Type>();
}

//----------------------------------------------------------------------------------------------------------------------
OV<CImage::Type> CImage::getTypeFromData(const CData& data)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	const	void*	bytePtr = *data.getUInt8Buffer();

	// Check for signatures
	// See https://stackoverflow.com/questions/4550296/how-to-identify-contents-of-a-byte-is-a-jpeg
	// GIF: 47 49 46 38
	if ((data.getByteCount() >= 2) && (*((UInt8*) bytePtr) == 0x42) && (*((UInt8*) bytePtr + 1) == 0x4D))
		// BMP: 42 4D
		return OV<Type>(kTypeBMP);
	else if ((data.getByteCount() >= 2) && (*((UInt8*) bytePtr) == 0xFF) && (*((UInt8*) bytePtr + 1) == 0xD8))
		// JPEG Raw:	FF D8 FF DB
		// JFIF:		FF D8 FF E0
		// EXIF:		FF D8 FF E1
		return OV<Type>(kTypeJPEG);
	else if ((data.getByteCount() >= 4) && (EndianU32_BtoN(*((const UInt32*) bytePtr)) == 0x89504E47))
		// PNG : 89 50 4E 47
		return OV<Type>(kTypePNG);
	else
		// Unknown
		return OV<Type>();
}

//----------------------------------------------------------------------------------------------------------------------
OV<CString> CImage::getDefaultFilenameExtension(Type type)
//----------------------------------------------------------------------------------------------------------------------
{
	// Check image type
	switch (type) {
		case kTypeBMP:	return OV<CString>(CString(OSSTR("bmp")));
		case kTypeJPEG:	return OV<CString>(CString(OSSTR("jpg")));
		case kTypePNG:	return OV<CString>(CString(OSSTR("png")));
		default:		return OV<CString>();
	}
}

//----------------------------------------------------------------------------------------------------------------------
OV<CString> CImage::getMIMEType(Type type)
//----------------------------------------------------------------------------------------------------------------------
{
	// Check image type
	switch (type) {
		case kTypeBMP:	return OV<CString>(CString(OSSTR("image/bmp")));
		case kTypeJPEG:	return OV<CString>(CString(OSSTR("image/jpeg")));
		case kTypePNG:	return OV<CString>(CString(OSSTR("image/png")));
		default:		return OV<CString>();
	}
}

//----------------------------------------------------------------------------------------------------------------------
TVResult<CData> CImage::getData(const CBitmap& bitmap, Type type)
//----------------------------------------------------------------------------------------------------------------------
{
	// Check image type
	switch (type) {
		case kTypeBMP:
			// BMP
			AssertFailUnimplemented();

			return TVResult<CData>(sErrorUnableToEncode);

		case kTypeJPEG:
			// JPEG
			return sEncodeJPEGData(bitmap);

		case kTypePNG:
			// PNG
			return sEncodePNGData(bitmap);

		case kTypeNV12: {
			// NV12
			AssertFailUnimplemented();

			return TVResult<CData>(CData::mEmpty);
		}

#if defined(TARGET_OS_WINDOWS)
		default:
			// Just to make compiler happy.  Will never get here.
			return TVResult<CData>(CData::mEmpty);
#endif
	}
}

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - Local proc definitions

//----------------------------------------------------------------------------------------------------------------------
TVResult<CBitmap> sDecodeBMPData(const CData& data)
//----------------------------------------------------------------------------------------------------------------------
{
	// See https://learn.microsoft.com/en-us/windows/win32/gdi/bitmap-storage
	//	Supports uncompressed 1, 4, and 8 bit palettized and 16, 24, and 32 bit direct color.  Run-length encoded and
	//	embedded JPEG/PNG data are not supported.

	// Setup
	struct SChannel {
				SChannel(UInt32 mask) : mMask(mask), mShift(0), mMaxValue(0)
					{
						// Check if have mask
						if (mMask != 0) {
							// Compute shift and max value
							while (((mMask >> mShift) & 1) == 0)
								mShift++;
							mMaxValue = mMask >> mShift;
						}
					}

		UInt8	get(UInt32 pixel, UInt8 defaultValue) const
					{
						// Scale to 8 bits
						return (mMaxValue != 0) ?
								(UInt8) (((UInt64) ((pixel & mMask) >> mShift) * 255 + mMaxValue / 2) / mMaxValue) :
								defaultValue;
					}

		// Properties
		UInt32	mMask;
		UInt32	mShift;
		UInt32	mMaxValue;
	};

	const	UInt8*				bytePtr = *data.getUInt8Buffer();
			CData::ByteCount	byteCount = data.getByteCount();

	auto	readUInt16 =
					[bytePtr](CData::ByteCount offset)
						{ return (UInt16) ((UInt16) bytePtr[offset] | ((UInt16) bytePtr[offset + 1] << 8)); };
	auto	readUInt32 =
					[bytePtr](CData::ByteCount offset)
						{ return (UInt32) bytePtr[offset] | ((UInt32) bytePtr[offset + 1] << 8) |
								((UInt32) bytePtr[offset + 2] << 16) | ((UInt32) bytePtr[offset + 3] << 24); };

	// Validate file header (14 bytes) and info header size
	if ((byteCount < 18) || (bytePtr[0] != 0x42) || (bytePtr[1] != 0x4D))
		// Not a BMP
		return TVResult<CBitmap>(sErrorUnableToDecode);

	UInt32	pixelDataOffset = readUInt32(10);
	UInt32	infoHeaderByteCount = readUInt32(14);
	if (((infoHeaderByteCount != 12) && (infoHeaderByteCount < 40)) ||
			((14 + (CData::ByteCount) infoHeaderByteCount) > byteCount))
		// Unsupported or truncated info header
		return TVResult<CBitmap>(sErrorUnableToDecode);

	// Read info header
	SInt32				width, height;
	UInt16				bitsPerPixel;
	UInt32				compression = 0;
	UInt32				paletteEntryCount = 0;
	UInt32				paletteEntryByteCount = 4;
	UInt32				masks[4] = {0, 0, 0, 0};
	CData::ByteCount	paletteOffset = 14 + (CData::ByteCount) infoHeaderByteCount;
	if (infoHeaderByteCount == 12) {
		// BITMAPCOREHEADER
		width = readUInt16(18);
		height = readUInt16(20);
		bitsPerPixel = readUInt16(24);
		paletteEntryByteCount = 3;
	} else {
		// BITMAPINFOHEADER, or a later version that extends it
		width = (SInt32) readUInt32(18);
		height = (SInt32) readUInt32(22);
		bitsPerPixel = readUInt16(28);
		compression = readUInt32(30);
		paletteEntryCount = readUInt32(46);

		if (infoHeaderByteCount >= 52) {
			// Have color masks
			masks[0] = readUInt32(54);
			masks[1] = readUInt32(58);
			masks[2] = readUInt32(62);
		}
		if (infoHeaderByteCount >= 56)
			// Have alpha mask
			masks[3] = readUInt32(66);

		if ((infoHeaderByteCount == 40) && ((compression == 3) || (compression == 6))) {
			// BI_BITFIELDS or BI_ALPHABITFIELDS - masks follow the header
			UInt32	maskCount = (compression == 6) ? 4 : 3;
			if ((paletteOffset + maskCount * 4) > byteCount)
				// Truncated
				return TVResult<CBitmap>(sErrorUnableToDecode);

			for (UInt32 i = 0; i < maskCount; i++)
				masks[i] = readUInt32(paletteOffset + i * 4);
			paletteOffset += maskCount * 4;
		}
	}

	// Validate format
	bool	isPalettized = (bitsPerPixel == 1) || (bitsPerPixel == 4) || (bitsPerPixel == 8);
	bool	isMasked = (bitsPerPixel == 16) || (bitsPerPixel == 32);
	if ((!isPalettized && !isMasked && (bitsPerPixel != 24)) ||
			((compression != 0) && (!isMasked || ((compression != 3) && (compression != 6)))))
		// Unsupported bit depth or compression
		return TVResult<CBitmap>(sErrorUnableToDecode);

	// Validate size - CBitmap rows are limited to 65535 bytes
	UInt32	rowCount = (height < 0) ? (UInt32) -(SInt64) height : (UInt32) height;
	if ((width < 1) || (rowCount < 1) || (rowCount > 0x7FFFFFFF) || (((UInt64) width * 4) > 0xFFFF))
		// Unsupported size
		return TVResult<CBitmap>(sErrorUnableToDecode);

	// Setup palette
	UInt32	maxPaletteEntryCount = isPalettized ? (1 << bitsPerPixel) : 0;
	if (!isPalettized)
		// No palette
		paletteEntryCount = 0;
	else if ((paletteEntryCount == 0) || (paletteEntryCount > maxPaletteEntryCount))
		// Full palette
		paletteEntryCount = maxPaletteEntryCount;
	if ((paletteOffset + (CData::ByteCount) paletteEntryCount * paletteEntryByteCount) > byteCount)
		// Truncated
		return TVResult<CBitmap>(sErrorUnableToDecode);

	// Setup masks - BI_RGB uses fixed color masks (writers that put real alpha in the 4th byte of 32 bit pixels say so
	//	via the alpha mask, so keep it)
	if (compression == 0) {
		// BI_RGB
		masks[0] = (bitsPerPixel == 16) ? 0x7C00 : 0x00FF0000;
		masks[1] = (bitsPerPixel == 16) ? 0x03E0 : 0x0000FF00;
		masks[2] = (bitsPerPixel == 16) ? 0x001F : 0x000000FF;
	}

	SChannel	red(masks[0]), green(masks[1]), blue(masks[2]), alpha(masks[3]);

	auto		readPixel =
						[bitsPerPixel, readUInt16, readUInt32](CData::ByteCount rowOffset, SInt32 x)
							{ return (bitsPerPixel == 16) ?
									(UInt32) readUInt16(rowOffset + (CData::ByteCount) x * 2) :
									readUInt32(rowOffset + (CData::ByteCount) x * 4); };

	// Validate pixel data - rows are padded to 4 bytes
	CData::ByteCount	rowByteCount = (((CData::ByteCount) bitsPerPixel * width + 31) / 32) * 4;
	if (((CData::ByteCount) pixelDataOffset + rowByteCount * rowCount) > byteCount)
		// Truncated
		return TVResult<CBitmap>(sErrorUnableToDecode);

	// Check for alpha - an alpha mask with every alpha value 0 means alpha is not actually in use
	bool	hasAlpha = false;
	if (isMasked && (alpha.mMaxValue != 0))
		// Check pixels
		for (UInt32 y = 0; (y < rowCount) && !hasAlpha; y++)
			for (SInt32 x = 0; (x < width) && !hasAlpha; x++)
				hasAlpha = (readPixel(pixelDataOffset + y * rowByteCount, x) & alpha.mMask) != 0;

	// Setup bitmap
	CBitmap	bitmap(S2DSizeS32(width, (SInt32) rowCount),
					hasAlpha ? CBitmap::kFormatRGBA8888 : CBitmap::kFormatRGB888);
	UInt8*	bitmapBytePtr = (UInt8*) *bitmap.getPixelData();
	UInt16	bitmapBytesPerRow = bitmap.getBytesPerRow();

	// Decode - rows are stored bottom-up unless the height is negative
	for (UInt32 y = 0; y < rowCount; y++) {
		// Setup
		CData::ByteCount	rowOffset = pixelDataOffset + ((height < 0) ? y : (rowCount - 1 - y)) * rowByteCount;
		UInt8*				pixelBytePtr = bitmapBytePtr + (CData::ByteCount) y * bitmapBytesPerRow;

		// Loop horizontally
		for (SInt32 x = 0; x < width; x++) {
			// Get color
			UInt8	r = 0, g = 0, b = 0, a = 0xFF;
			if (isPalettized) {
				// Palette index
				CData::ByteCount	bitOffset = (CData::ByteCount) x * bitsPerPixel;
				UInt32				index =
											(bytePtr[rowOffset + bitOffset / 8] >>
															(8 - bitsPerPixel - (UInt32) (bitOffset % 8))) &
													(maxPaletteEntryCount - 1);
				if (index < paletteEntryCount) {
					// In palette
					CData::ByteCount	paletteEntryOffset =
												paletteOffset + (CData::ByteCount) index * paletteEntryByteCount;
					b = bytePtr[paletteEntryOffset];
					g = bytePtr[paletteEntryOffset + 1];
					r = bytePtr[paletteEntryOffset + 2];
				}
			} else if (bitsPerPixel == 24) {
				// BGR
				CData::ByteCount	pixelOffset = rowOffset + (CData::ByteCount) x * 3;
				b = bytePtr[pixelOffset];
				g = bytePtr[pixelOffset + 1];
				r = bytePtr[pixelOffset + 2];
			} else {
				// Masked
				UInt32	pixel = readPixel(rowOffset, x);
				r = red.get(pixel, 0);
				g = green.get(pixel, 0);
				b = blue.get(pixel, 0);
				a = alpha.get(pixel, 0xFF);
			}

			// Store
			*pixelBytePtr++ = r;
			*pixelBytePtr++ = g;
			*pixelBytePtr++ = b;
			if (hasAlpha)
				*pixelBytePtr++ = a;
		}
	}

	return TVResult<CBitmap>(bitmap);
}

// Silence warning C4611 for the JPEG decoding and encoding functions
#if defined(TARGET_OS_WINDOWS)
	#pragma warning(push)
	#pragma warning(disable: 4611)
#endif

//----------------------------------------------------------------------------------------------------------------------
TVResult<CBitmap> sDecodeJPEGData(const CData& data)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	CBitmap 		bitmap;
	SJPEGErrorInfo	jpegErrorInfo;

	// Specify data source
	jpeg_source_mgr	jpegSourceInfo = {0};
	jpegSourceInfo.next_input_byte = nil;
	jpegSourceInfo.bytes_in_buffer = 0;
	jpegSourceInfo.init_source = sJPEGSourceInit;
	jpegSourceInfo.fill_input_buffer = sJPEGFillInputBuffer;
	jpegSourceInfo.skip_input_data = sJPEGSkipInputData;
	jpegSourceInfo.resync_to_restart = jpeg_resync_to_restart;
	jpegSourceInfo.term_source = sJPEGSourceTerminate;

	jpeg_decompress_struct	jpegDecompressInfo;
	jpeg_create_decompress(&jpegDecompressInfo);
	jpegDecompressInfo.err = jpeg_std_error(&jpegErrorInfo);
	jpegErrorInfo.error_exit = sJPEGErrorExit;
	jpegDecompressInfo.client_data = (void*) &data;
	jpegDecompressInfo.src = &jpegSourceInfo;

	// Establish setjmp return context
	if (setjmp(jpegErrorInfo.mSetjmpBuffer)) {
		// If we get here, the JPEG code has signaled an error.
		SError	error(sErrorDomain, -1,
						CString(jpegErrorInfo.mErrorMessage, sizeof(jpegErrorInfo.mErrorMessage),
								CString::kEncodingASCII));
		jpeg_destroy_decompress(&jpegDecompressInfo);

		return TVResult<CBitmap>(error);
	}

	// Read parameters
	jpeg_read_header(&jpegDecompressInfo, TRUE);

	// Output RGB
	jpegDecompressInfo.out_color_space = JCS_RGB;

	// Start the decompressor
	jpeg_start_decompress(&jpegDecompressInfo);

	// Setup bitmap
	bitmap =
			CBitmap(S2DSizeS32(jpegDecompressInfo.output_width, jpegDecompressInfo.output_height),
					CBitmap::kFormatRGB888);

	// Decompress the image
	JSAMPLE*	bytePtr = (JSAMPLE*) *bitmap.getPixelData();
	UInt16		bytesPerRow = bitmap.getBytesPerRow();
	while (jpegDecompressInfo.output_scanline < jpegDecompressInfo.output_height) {
		// Do the work
		JSAMPLE*	samplePtr = bytePtr + jpegDecompressInfo.output_scanline * bytesPerRow;
		jpeg_read_scanlines(&jpegDecompressInfo, &samplePtr, 1);
	}

	// Finish decompression
	jpeg_finish_decompress(&jpegDecompressInfo);

	// Cleanup
	jpeg_destroy_decompress(&jpegDecompressInfo);

	return TVResult<CBitmap>(bitmap);
}

//----------------------------------------------------------------------------------------------------------------------
TVResult<CData> sEncodeJPEGData(const CBitmap& bitmap)
//----------------------------------------------------------------------------------------------------------------------
{
	// Validate dimensions (libjpeg rejects empty images and images larger than JPEG_MAX_DIMENSION)
	if ((bitmap.getSize().mWidth < 1) || (bitmap.getSize().mWidth > JPEG_MAX_DIMENSION) ||
			(bitmap.getSize().mHeight < 1) || (bitmap.getSize().mHeight > JPEG_MAX_DIMENSION))
		// Can't encode
		return TVResult<CData>(sErrorUnableToEncode);

	// Compose color setup
	int				inputComponents;
	J_COLOR_SPACE	inColorSpace;
	switch (bitmap.getFormat()) {
		case CBitmap::kFormatRGB888:	inputComponents = 3; inColorSpace = JCS_RGB; break;
		case CBitmap::kFormatRGBA8888:	inputComponents = 4; inColorSpace = JCS_EXT_RGBA; break;
		case CBitmap::kFormatARGB8888:	inputComponents = 4; inColorSpace = JCS_EXT_ARGB; break;
		default:						return TVResult<CData>(sErrorUnableToEncode);
	}

	// Specify data destination (accumulate into a growing CData; the scratch window is inline in the context)
	CData					data;
	SJPEGDataDestination	jpegDestination;
	jpegDestination.mManager.init_destination = sJPEGDestinationInit;
	jpegDestination.mManager.empty_output_buffer = sJPEGDestinationEmptyBuffer;
	jpegDestination.mManager.term_destination = sJPEGDestinationTerminate;
	jpegDestination.mData = &data;

	// Setup JPEG compression object
	SJPEGErrorInfo			jpegErrorInfo;

	jpeg_compress_struct	jpegCompressInfo;
	jpeg_create_compress(&jpegCompressInfo);
	jpegCompressInfo.err = jpeg_std_error(&jpegErrorInfo);
	jpegErrorInfo.error_exit = sJPEGErrorExit;
	jpegCompressInfo.client_data = nil;
	jpegCompressInfo.dest = &jpegDestination.mManager;

	// Establish setjmp return context
	if (setjmp(jpegErrorInfo.mSetjmpBuffer)) {
		// If we get here, the JPEG code has signaled an error (e.g. out of memory)
		SError	error(sErrorDomain, -1,
						CString(jpegErrorInfo.mErrorMessage, sizeof(jpegErrorInfo.mErrorMessage),
								CString::kEncodingASCII));
		jpeg_destroy_compress(&jpegCompressInfo);

		return TVResult<CData>(error);
	}

	// Set parameters for compression
	jpegCompressInfo.image_width = bitmap.getSize().mWidth;
	jpegCompressInfo.image_height = bitmap.getSize().mHeight;
	jpegCompressInfo.input_components = inputComponents;
	jpegCompressInfo.in_color_space = inColorSpace;
	jpeg_set_defaults(&jpegCompressInfo);

	// Start compressor
	jpeg_start_compress(&jpegCompressInfo, TRUE);

	// Encode all scanlines
	int			row_stride = bitmap.getBytesPerRow();
	JSAMPLE*	image_buffer = (JSAMPLE*) *bitmap.getPixelData();
	while (jpegCompressInfo.next_scanline < jpegCompressInfo.image_height) {
		// Do the compression
		JSAMPROW 	row_pointer[1] = {0};
		row_pointer[0] = &image_buffer[jpegCompressInfo.next_scanline * row_stride];
		jpeg_write_scanlines(&jpegCompressInfo, row_pointer, 1);
	}

	// Finish compression
	jpeg_finish_compress(&jpegCompressInfo);

	// Cleanup
	jpeg_destroy_compress(&jpegCompressInfo);

	return TVResult<CData>(data);
}

#if defined(TARGET_OS_WINDOWS)
	#pragma warning(pop)
#endif

//----------------------------------------------------------------------------------------------------------------------
void sJPEGDestinationInit(j_compress_ptr jpegInfoPtr)
//----------------------------------------------------------------------------------------------------------------------
{
	// Point libjpeg at our scratch window
	SJPEGDataDestination*	destination = (SJPEGDataDestination*) jpegInfoPtr->dest;
	destination->mManager.next_output_byte = destination->mBuffer;
	destination->mManager.free_in_buffer = sizeof(destination->mBuffer);
}

//----------------------------------------------------------------------------------------------------------------------
boolean sJPEGDestinationEmptyBuffer(j_compress_ptr jpegInfoPtr)
//----------------------------------------------------------------------------------------------------------------------
{
	// Scratch window is full - append all of it to the accumulator and reset the window
	SJPEGDataDestination*	destination = (SJPEGDataDestination*) jpegInfoPtr->dest;
	destination->mData->append(destination->mBuffer, sizeof(destination->mBuffer));
	destination->mManager.next_output_byte = destination->mBuffer;
	destination->mManager.free_in_buffer = sizeof(destination->mBuffer);

	return TRUE;
}

//----------------------------------------------------------------------------------------------------------------------
void sJPEGDestinationTerminate(j_compress_ptr jpegInfoPtr)
//----------------------------------------------------------------------------------------------------------------------
{
	// Append whatever remains in the scratch window to the accumulator
	SJPEGDataDestination*	destination = (SJPEGDataDestination*) jpegInfoPtr->dest;
	CData::ByteCount		byteCount = sizeof(destination->mBuffer) - destination->mManager.free_in_buffer;
	if (byteCount > 0)
		destination->mData->append(destination->mBuffer, byteCount);
}

//----------------------------------------------------------------------------------------------------------------------
void sJPEGSourceInit(j_decompress_ptr jpegInfoPtr)
//----------------------------------------------------------------------------------------------------------------------
{
	// Update
	jpegInfoPtr->src->next_input_byte = nil;
	jpegInfoPtr->src->bytes_in_buffer = 0;
}

//----------------------------------------------------------------------------------------------------------------------
void sJPEGSourceTerminate(j_decompress_ptr jpegInfoPtr)
//----------------------------------------------------------------------------------------------------------------------
{
}

//----------------------------------------------------------------------------------------------------------------------
boolean sJPEGFillInputBuffer(j_decompress_ptr jpegInfoPtr)
//----------------------------------------------------------------------------------------------------------------------
{
	if (jpegInfoPtr->src->next_input_byte != nil) {
		// 2nd time, no more data
		(jpegInfoPtr)->err->msg_code = JERR_INPUT_EOF;
		(*(jpegInfoPtr)->err->error_exit)((j_common_ptr) (jpegInfoPtr));

		return FALSE;
	} else {
		// 1st time, point to data
		CData*	data = (CData*) jpegInfoPtr->client_data;

		jpegInfoPtr->src->next_input_byte = (const JOCTET*) *data->getUInt8Buffer();
		jpegInfoPtr->src->bytes_in_buffer = data->getByteCount();

		return TRUE;
	}
}

//----------------------------------------------------------------------------------------------------------------------
void sJPEGSkipInputData(j_decompress_ptr jpegInfoPtr, long byteCount)
//----------------------------------------------------------------------------------------------------------------------
{
	if (jpegInfoPtr->src->bytes_in_buffer > (size_t) byteCount) {
		// Advance the byte pointer
		jpegInfoPtr->src->next_input_byte += byteCount;
		jpegInfoPtr->src->bytes_in_buffer -= byteCount;
	} else {
		// Done
		(jpegInfoPtr)->err->msg_code = JERR_INPUT_EOF;
		(*(jpegInfoPtr)->err->error_exit)((j_common_ptr) (jpegInfoPtr));
	}
}

//----------------------------------------------------------------------------------------------------------------------
void sJPEGErrorExit(j_common_ptr jpegInfoPtr)
//----------------------------------------------------------------------------------------------------------------------
{
	SJPEGErrorInfo*	errorInfo = (SJPEGErrorInfo*) jpegInfoPtr->err;

	// Capture error message
	(*jpegInfoPtr->err->format_message)(jpegInfoPtr, errorInfo->mErrorMessage);

	// Done
	longjmp(errorInfo->mSetjmpBuffer, 1);
}

//----------------------------------------------------------------------------------------------------------------------
void sDecodeNV12Data(const CData& data, const S2DSizeS32& size, CBitmap& bitmap, const S2DRectS32& rect)
//----------------------------------------------------------------------------------------------------------------------
{
	// Based on implementation by Andre Chen, see https://github.com/andrechen/yuv2rgb

	// Setup
	I<CBitmap::RowWriter>	rowWriter0 = bitmap.getRowWriter(0);
	I<CBitmap::RowWriter>	rowWriter1 = bitmap.getRowWriter(1);

	// Loop vertially
	const UInt8* y0Ptr = *data.getUInt8Buffer();
	const UInt8* y1Ptr = y0Ptr + size.mWidth;
	const UInt8* uvPtr = y0Ptr + size.mWidth * size.mHeight;
	for (SInt32 y = 0; y < size.mHeight; y += 2, y0Ptr += size.mWidth, y1Ptr += size.mWidth) {
		// Setup
		bool	writeRow0;
		if ((y >= rect.getMinY() && (y < rect.getMaxY()))) {
			// Do this y
			rowWriter0 = bitmap.getRowWriter(y - rect.getMinY());
			writeRow0 = true;
		} else
			// Skip this y
			writeRow0 = false;

		bool	writeRow1;
		if (((y + 1) >= rect.getMinY() && ((y + 1) < rect.getMaxY()))) {
			// Do this y
			rowWriter1 = bitmap.getRowWriter((y + 1) - rect.getMinY());
			writeRow1 = true;
		} else
			// Skip this y
			writeRow1 = false;

		// Loop horizontally
		for (SInt32 x = 0; x < size.mWidth; x += 2) {
			// Get source ys
			SInt32	y00 = (*y0Ptr++) - 16;
			y00 = (y00 > 0) ? 298 * y00 : 0;

			SInt32	y01 = (*y0Ptr++) - 16;
			y01 = (y01 > 0) ? 298 * y01 : 0;

			SInt32	y10 = (*y1Ptr++) - 16;
			y10 = (y10 > 0) ? 298 * y10 : 0;

			SInt32	y11 = (*y1Ptr++) - 16;
			y11 = (y11 > 0) ? 298 * y11 : 0;

			// Load U and V
			SInt32	v = (*uvPtr++) - 128;
			SInt32	u = (*uvPtr++) - 128;

			// Calculate RGB adjustments
			SInt32	dR = 128 + 409 * v;
			SInt32	dG = 128 - 100 * u - 208 * v;
			SInt32	dB = 128 + 516 * u;

			// Store RGB
			SInt32	r, g, b;

			if (writeRow0 && (x >= rect.getMinX() && (x < rect.getMaxX()))) {
				// Store this pixel
				r = y00 + dR; g = y00 + dG; b = y00 + dB;
				rowWriter0->write(
						CBitmap::PixelDataRGB888((r > 0) ? (r < 65535 ? (UInt8) (r >> 8) : 0xff) : 0,
								(g > 0) ? (g < 65535 ? (UInt8) (g >> 8) : 0xff) : 0,
								(b > 0) ? (b < 65535 ? (UInt8) (b >> 8) : 0xff) : 0));
			}

			if (writeRow0 && ((x + 1) >= rect.getMinX() && ((x + 1) < rect.getMaxX()))) {
				// Store this pixel
				r = y01 + dR; g = y01 + dG; b = y01 + dB;
				rowWriter0->write(
						CBitmap::PixelDataRGB888((r > 0) ? (r < 65535 ? (UInt8) (r >> 8) : 0xff) : 0,
								(g > 0) ? (g < 65535 ? (UInt8) (g >> 8) : 0xff) : 0,
								(b > 0) ? (b < 65535 ? (UInt8) (b >> 8) : 0xff) : 0));
			}

			if (writeRow1 && (x >= rect.getMinX() && (x < rect.getMaxX()))) {
				// Store this pixel
				r = y10 + dR; g = y10 + dG; b = y10 + dB;
				rowWriter1->write(
						CBitmap::PixelDataRGB888((r > 0) ? (r < 65535 ? (UInt8) (r >> 8) : 0xff) : 0,
								(g > 0) ? (g < 65535 ? (UInt8) (g >> 8) : 0xff) : 0,
								(b > 0) ? (b < 65535 ? (UInt8) (b >> 8) : 0xff) : 0));
			}

			if (writeRow1 && ((x + 1) >= rect.getMinX() && ((x + 1) < rect.getMaxX()))) {
				// Store this pixel
				r = y11 + dR; g = y11 + dG; b = y11 + dB;
				rowWriter1->write(
						CBitmap::PixelDataRGB888((r > 0) ? (r < 65535 ? (UInt8) (r >> 8) : 0xff) : 0,
								(g > 0) ? (g < 65535 ? (UInt8) (g >> 8) : 0xff) : 0,
								(b > 0) ? (b < 65535 ? (UInt8) (b >> 8) : 0xff) : 0));
			}
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------
TVResult<CBitmap> sDecodePNGData(const CData& data)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	png_image	pngImage;
	memset(&pngImage, 0, sizeof(png_image));
	pngImage.version = PNG_IMAGE_VERSION;
	if (png_image_begin_read_from_memory(&pngImage, *data.getUInt8Buffer(), data.getByteCount()) == 0)
		// Nope!
		return TVResult<CBitmap>(sErrorUnableToDecode);

	// Setup bitmap
	CBitmap::Format	bitmapFormat;
	if (pngImage.format & PNG_FORMAT_FLAG_ALPHA) {
		// Have alpha
		bitmapFormat = CBitmap::kFormatRGBA8888;
		pngImage.format = PNG_FORMAT_RGBA;
	} else {
		// No alpha
		bitmapFormat = CBitmap::kFormatRGB888;
		pngImage.format = PNG_FORMAT_RGB;
	}

	CBitmap	bitmap(S2DSizeS32(pngImage.width, pngImage.height), bitmapFormat);
	if (png_image_finish_read(&pngImage, nil, *bitmap.getPixelData(), bitmap.getBytesPerRow(), nil) == 0)
		// Something went wrong
		return TVResult<CBitmap>(sErrorUnableToDecode);

	return TVResult<CBitmap>(bitmap);
}

//----------------------------------------------------------------------------------------------------------------------
TVResult<CData> sEncodePNGData(const CBitmap& bitmap)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	png_image	pngImage;
	memset(&pngImage, 0, sizeof(png_image));
	pngImage.version = PNG_IMAGE_VERSION;
	pngImage.width = bitmap.getSize().mWidth;
	pngImage.height = bitmap.getSize().mHeight;

	switch (bitmap.getFormat()) {
		case CBitmap::kFormatRGB888:
			// RGB888
			pngImage.format = PNG_FORMAT_RGB;
			break;

		case CBitmap::kFormatRGBA8888:
			// RGBA8888
			pngImage.format = PNG_FORMAT_RGBA;
			break;

		case CBitmap::kFormatARGB8888:
			// ARGB8888
			pngImage.format = PNG_FORMAT_ARGB;
			break;

		default:
			// The rest - unsupported
			return TVResult<CData>(sErrorUnableToEncode);
	}

	// Write
	// Note: allocate libpng's guaranteed upper bound for the PNG stream rather than the raw pixel byte count.
	//	For small images, PNG container overhead can exceed the uncompressed pixel size, so sizing to the pixel
	//	byte count would be too small.  PNG_IMAGE_PNG_SIZE_MAX(...) is always larger than the source image and is
	//	never fully filled, so a single write call always succeeds.
	png_alloc_size_t	allocatedByteCount = PNG_IMAGE_PNG_SIZE_MAX(pngImage);
	CData				data(allocatedByteCount);
	TBuffer<UInt8>		dataBuffer = data.getMutableBuffer(allocatedByteCount);
	png_alloc_size_t	byteCount = dataBuffer.getByteCount();
	png_image_write_to_memory(&pngImage, *dataBuffer, &byteCount, 0, *bitmap.getPixelData(), bitmap.getBytesPerRow(),
			nil);

	return TVResult<CData>(data.subData(0, byteCount));
}
