//----------------------------------------------------------------------------------------------------------------------
//	CString.cpp			©2018 Stevo Brock	All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include "CString.h"

#include "CData.h"
#include "TBuffer.h"

//----------------------------------------------------------------------------------------------------------------------
// MARK: Local data

const	UInt64	kDisplayAsKBThreshhold = 3997;
const	UInt64	kDisplayAsMBThreshHold = 1000 * 1000;
const	UInt64	kDisplayAsGBThreshHold = 1000 * 1000 * 1000;

const	UInt64	kDisplayAsKiBThreshhold = 4097;
const	UInt64	kDisplayAsMiBThreshHold = 1000 * 1024;
const	UInt64	kDisplayAsGiBThreshHold = 1024 * 1024 * 1024;

//----------------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------------
// MARK: - CString

// MARK: Properties

const	CString	CString::mEmpty;

const	CString	CString::mBraceOpen(OSSTR("{"));
const	CString	CString::mBraceClose(OSSTR("}"));
const	CString	CString::mColon(OSSTR(":"));
const	CString	CString::mComma(OSSTR(","));
const	CString	CString::mDoubleQuote(OSSTR("\""));
const	CString	CString::mEqualSign(OSSTR("="));
const	CString	CString::mHyphen(OSSTR("-"));
const	CString	CString::mNull(OSSTR("\0"));
const	CString	CString::mParenthesisClose(OSSTR(")"));
const	CString	CString::mParenthesisOpen(OSSTR("("));
const	CString	CString::mPercent(OSSTR("%"));
const	CString	CString::mPeriod(OSSTR("."));
const	CString	CString::mSemiColon(OSSTR(";"));
const	CString	CString::mSlash(OSSTR("/"));
const	CString	CString::mSpace(OSSTR(" "));
const	CString	CString::mSpaceX4(OSSTR("    "));
const	CString	CString::mTab(OSSTR("\t"));
const	CString	CString::mUnderscore(OSSTR("_"));
const	CString	CString::mVerticalBar(OSSTR("|"));

const	CString	CString::mLinefeed(OSSTR("\r"));
const	CString	CString::mLineFeedNewline(OSSTR("\r\n"));
const	CString	CString::mNewline(OSSTR("\n"));
const	CString	CString::mNewlineLinefeed(OSSTR("\n\r"));

#if defined(TARGET_OS_IOS) || defined(TARGET_OS_MACOS) || defined(TARGET_OS_TVOS) || defined(TARGET_OS_WATCHOS)
	const	CString	CString::mPlatformDefaultNewline(OSSTR("\n"));
#elif defined(TARGET_OS_LINUX)
	const	CString	CString::mPlatformDefaultNewline(OSSTR("\n"));
#elif defined(TARGET_OS_WINDOWS)
	const	CString	CString::mPlatformDefaultNewline(OSSTR("\r\n"));
#endif

// MARK: Lifecycle methods

//----------------------------------------------------------------------------------------------------------------------
CString::CString(const char chars[], CString::Length maxLength, Encoding encoding)
//----------------------------------------------------------------------------------------------------------------------
{
	// Init
	init();

	// Finish setting up
	*this = CString((const void*) chars, (UInt32) ::strnlen(chars, maxLength), encoding);
}

//----------------------------------------------------------------------------------------------------------------------
CString::CString(UInt64 value, SpecialFormattingOptions options) : CHashable()
//----------------------------------------------------------------------------------------------------------------------
{
	// Init
	init();

	// Check options
	if (options & kSpecialFormattingOptionsBytesDecimal) {
		// Bytes - Decimal
		if (options & kSpecialFormattingOptionsBytesDecimalDoEasyRead) {
			if (value > kDisplayAsGBThreshHold)
				*this = CString((Float64) value / (1000.0 * 1000.0 * 1000.0), 0, 2) + CString(OSSTR("GB"));
			else if (value > kDisplayAsMBThreshHold)
				*this = CString((Float64) value / (1000.0 * 1000.0), 0, 2) + CString(OSSTR("MB"));
			else if (value > kDisplayAsKBThreshhold)
				*this = CString((Float64) value / 1000.0, 0, 2) + CString(OSSTR("KB"));
			else {
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExact)
					*this = CString::mEmpty;
				else
					*this = CString(value) + CString(OSSTR(" bytes"));
			}
		}

		if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExact) {
			// Display exact byte count
			if ((options & kSpecialFormattingOptionsBytesDecimalDoEasyRead) && (value > kDisplayAsKBThreshhold))
				*this += CString(OSSTR(" ("));

			UInt64	valueCopy = value;
			bool	displayZeros = false;
			if (valueCopy > 1000000000000LL) {
				*this += CString(valueCopy / 1000000000000LL, 3);
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000000000000LL;
				displayZeros = true;
			}

			if (valueCopy > 1000000000) {
				*this += CString(valueCopy / 1000000000, displayZeros ? 3 : 0, displayZeros);
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000000000;
				displayZeros = true;
			} else if (displayZeros) {
				*this += CString(OSSTR("000"));
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
			}

			if (valueCopy > 1000000) {
				*this += CString(valueCopy / 1000000, displayZeros ? 3 : 0, displayZeros);
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000000;
				displayZeros = true;
			} else if (displayZeros) {
				*this += CString(OSSTR("000"));
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
			}

			if (valueCopy > 1000) {
				*this += CString(valueCopy / 1000, displayZeros ? 3 : 0, displayZeros);
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000;
				displayZeros = true;
			} else if (displayZeros) {
				*this += CString(OSSTR("000"));
				if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
			}

			*this += CString(valueCopy, displayZeros ? 3 : 0, displayZeros);
			if (options & kSpecialFormattingOptionsBytesDecimalDoOrAddExactAddLabel)
				*this += CString(OSSTR(" bytes"));

			if ((options & kSpecialFormattingOptionsBytesDecimalDoEasyRead) && (value > kDisplayAsKBThreshhold))
				*this += CString(OSSTR(")"));
		}
	} else if (options & kSpecialFormattingOptionsBytesBinary) {
		// Bytes - Binary
		if (options & kSpecialFormattingOptionsBytesBinaryDoEasyRead) {
			if (value > kDisplayAsGiBThreshHold)
				*this = CString((Float64) value / (1024.0 * 1024.0 * 1024.0), 0, 2) + CString(OSSTR("GiB"));
			else if (value > kDisplayAsMiBThreshHold)
				*this = CString((Float64) value / (1024.0 * 1024.0), 0, 2) + CString(OSSTR("MiB"));
			else if (value > kDisplayAsKiBThreshhold)
				*this = CString((Float64) value / 1024.0, 0, 2) + CString(OSSTR("KiB"));
			else {
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExact)
					*this = CString::mEmpty;
				else
					*this = CString(value) + CString(OSSTR(" bytes"));
			}
		}

		if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExact) {
			// Display exact byte count
			if ((options & kSpecialFormattingOptionsBytesBinaryDoEasyRead) && (value > kDisplayAsKiBThreshhold))
				*this += CString(OSSTR(" ("));

			UInt64	valueCopy = value;
			bool	displayZeros = false;
			if (valueCopy > 1000000000000LL) {
				*this += CString(valueCopy / 1000000000000LL, 3);
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000000000000LL;
				displayZeros = true;
			}

			if (valueCopy > 1000000000) {
				*this += CString(valueCopy / 1000000000, displayZeros ? 3 : 0, displayZeros);
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000000000;
				displayZeros = true;
			} else if (displayZeros) {
				*this += CString(OSSTR("000"));
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
			}

			if (valueCopy > 1000000) {
				*this += CString(valueCopy / 1000000, displayZeros ? 3 : 0, displayZeros);
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000000;
				displayZeros = true;
			} else if (displayZeros) {
				*this += CString(OSSTR("000"));
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
			}

			if (valueCopy > 1000) {
				*this += CString(valueCopy / 1000, displayZeros ? 3 : 0, displayZeros);
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
				valueCopy %= 1000;
				displayZeros = true;
			} else if (displayZeros) {
				*this += CString(OSSTR("000"));
				if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactUseCommas)
					*this += CString(OSSTR(","));
			}

			*this += CString(valueCopy, displayZeros ? 3 : 0, displayZeros);
			if (options & kSpecialFormattingOptionsBytesBinaryDoOrAddExactAddLabel)
				*this += CString(OSSTR(" bytes"));

			if ((options & kSpecialFormattingOptionsBytesBinaryDoEasyRead) && (value > kDisplayAsKiBThreshhold))
				*this += CString(OSSTR(")"));
		}
	} else if (options & kSpecialFormattingOptionsCurrencyDollars) {
		// Currency - Dollars
		if (options & kSpecialFormattingOptionsCurrencyDollarsAddDollarsign)
			*this += CString(OSSTR("$"));

		if (options & kSpecialFormattingOptionsCurrencyDollarsUseCommas) {
			// Use commas
			UInt64	dollars = value / 100, temp = 10;
			UInt32	digitsCount = 1;
			for (temp = 10; temp <= dollars; temp *= 10)
				digitsCount++;

			temp /= 10;
			do {
				UInt64	digit = dollars / temp;
				dollars -= digit * temp;
				temp /= 10;

				*this += CString(digit);
				if ((digitsCount > 1) && (((digitsCount - 1) % 3) == 0))
					*this += CString(OSSTR(","));

				digitsCount--;
			} while (digitsCount > 0);
		} else
			*this += CString(value / 100);

		if (options & kSpecialFormattingOptionsCurrencyDollarsAddCents)
			*this += CString(OSSTR(".")) + CString(value % 100, 2, true);
	}
}

//----------------------------------------------------------------------------------------------------------------------
CString::CString(const CData& data, Encoding encoding)
//----------------------------------------------------------------------------------------------------------------------
{
	// Init
	init();

	// Finish setting up
	*this = CString(*data.getUInt8Buffer(), (UInt32) data.getByteCount(), encoding);
}

//----------------------------------------------------------------------------------------------------------------------
CString::CString(const TBuffer<UInt8>& buffer, Encoding encoding)
//----------------------------------------------------------------------------------------------------------------------
{
	// Init
	init();

	// Finish setting up
	*this = CString(TBuffer<const UInt8>(*buffer, buffer.getByteCount()), encoding);
}

// MARK: Instance methods

//----------------------------------------------------------------------------------------------------------------------
OV<Float32> CString::getOVFloat32() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetFloatingPoint)) ? OV<Float32>(getFloat32()) : OV<Float32>();
}

//----------------------------------------------------------------------------------------------------------------------
OV<Float64> CString::getOVFloat64() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetFloatingPoint)) ? OV<Float64>(getFloat64()) : OV<Float64>();
}

//----------------------------------------------------------------------------------------------------------------------
SInt8 CString::getSInt8(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return (SInt8) ::strtol(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<SInt8> CString::getOVSInt8() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<SInt8>(getSInt8()) : OV<SInt8>();
}

//----------------------------------------------------------------------------------------------------------------------
SInt16 CString::getSInt16(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return (SInt16) ::strtol(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<SInt16> CString::getOVSInt16() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<SInt16>(getSInt16()) : OV<SInt16>();
}

//----------------------------------------------------------------------------------------------------------------------
SInt32 CString::getSInt32(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return (SInt32) ::strtol(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<SInt32> CString::getOVSInt32() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<SInt32>(getSInt32()) : OV<SInt32>();
}

//----------------------------------------------------------------------------------------------------------------------
SInt64 CString::getSInt64(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return ::strtoll(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<SInt64> CString::getOVSInt64() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<SInt64>(getSInt64()) : OV<SInt64>();
}

//----------------------------------------------------------------------------------------------------------------------
UInt8 CString::getUInt8(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return (UInt8) ::strtoul(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<UInt8> CString::getOVUInt8() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<UInt8>(getUInt8()) : OV<UInt8>();
}

//----------------------------------------------------------------------------------------------------------------------
UInt16 CString::getUInt16(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return (UInt16) ::strtoul(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<UInt16> CString::getOVUInt16() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<UInt16>(getUInt16()) : OV<UInt16>();
}

//----------------------------------------------------------------------------------------------------------------------
UInt32 CString::getUInt32(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return (UInt32) ::strtoul(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<UInt32> CString::getOVUInt32() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<UInt32>(getUInt32()) : OV<UInt32>();
}

//----------------------------------------------------------------------------------------------------------------------
OSType CString::getOSType() const
//----------------------------------------------------------------------------------------------------------------------
{
	return EndianU32_BtoN(*((UInt32*) *getUTF8String()));
}

//----------------------------------------------------------------------------------------------------------------------
UInt64 CString::getUInt64(UInt8 base) const
//----------------------------------------------------------------------------------------------------------------------
{
	return ::strtoull(*getUTF8String(), nil, base);
}

//----------------------------------------------------------------------------------------------------------------------
OV<UInt64> CString::getOVUInt64() const
//----------------------------------------------------------------------------------------------------------------------
{
	return (!isEmpty() && containsOnly(kCharacterSetDecimalDigit)) ? OV<UInt64>(getUInt64()) : OV<UInt64>();
}

//----------------------------------------------------------------------------------------------------------------------
UInt64 CString::getAsByteCount() const
//----------------------------------------------------------------------------------------------------------------------
{
	CString	string = uppercased();

	if (string.contains(CString(OSSTR("GIB")), kContainsOptionsCaseInsensitive))
		return (UInt64) (getFloat64() * 1024.0 * 1024.0 * 1024.0);
	if (string.contains(CString(OSSTR("GB")), kContainsOptionsCaseInsensitive))
		return (UInt64) (getFloat64() * 1000.0 * 1000.0 * 1000.0);
	else if (string.contains(CString(OSSTR("MIB")), kContainsOptionsCaseInsensitive))
		return (UInt64) (getFloat64() * 1024.0 * 1024.0);
	else if (string.contains(CString(OSSTR("MB")), kContainsOptionsCaseInsensitive))
		return (UInt64) (getFloat64() * 1000.0 * 1000.0);
	else if (string.contains(CString(OSSTR("KIB")), kContainsOptionsCaseInsensitive))
		return (UInt64) (getFloat64() * 1024.0);
	else if (string.contains(CString(OSSTR("KB")), kContainsOptionsCaseInsensitive))
		return (UInt64) (getFloat64() * 1000.0);
	else
		return getUInt64();
}

//----------------------------------------------------------------------------------------------------------------------
CData CString::getUTF8Data() const
//----------------------------------------------------------------------------------------------------------------------
{
	return *getData(kEncodingUTF8);
}

//----------------------------------------------------------------------------------------------------------------------
bool CString::isValidEmailAddress() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Must have at least one "@"
	TArray<CString>	array1 = components(CString(OSSTR("@")));
	bool			isValid = array1.getCount() >= 2;
	if (isValid) {
		// Before the last "@", can be pretty much anything.
		TArray<CString>	array2 = array1[array1.getCount() - 1].components(CString(OSSTR(".")));

		// After the last "@", must have at least one "."
		isValid = array2.getCount() >= 2;

		// Each segment separated by "." must have at least one character
		for (CArray::ItemIndex i = 0; isValid && (i < array2.getCount()); i++)
			isValid = !array2[i].isEmpty();

		if (isValid) {
			// The last segment must be an established domain or 2 letter country code
			CString	string = array2.getLast();
			isValid =
					(string == CString(OSSTR("aero"))) ||
					(string == CString(OSSTR("biz"))) ||
					(string == CString(OSSTR("com"))) ||
					(string == CString(OSSTR("edu"))) ||
					(string == CString(OSSTR("gov"))) ||
					(string == CString(OSSTR("jobs"))) ||
					(string == CString(OSSTR("info"))) ||
					(string == CString(OSSTR("mil"))) ||
					(string == CString(OSSTR("mobi"))) ||
					(string == CString(OSSTR("museum"))) ||
					(string == CString(OSSTR("name"))) ||
					(string == CString(OSSTR("net"))) ||
					(string == CString(OSSTR("org"))) ||
					(string.getLength() == 2);
		}
	}

	return isValid;
}

//----------------------------------------------------------------------------------------------------------------------
bool CString::isValidURL() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Check if empty
	if (isEmpty())
		// Empty
		return false;

	// A URL (RFC 3986 URI reference) contains only letters, digits, the unreserved and reserved punctuation, and "%"
	//	followed by two hexadecimal digits
	TBuffer<UTF32Char>	characters = getUTF32Chars();
	for (UInt64 i = 0; i < characters.getCount(); i++) {
		// Check character
		UTF32Char	character = characters[i];
		if (((character >= 'A') && (character <= 'Z')) || ((character >= 'a') && (character <= 'z')) ||
				((character >= '0') && (character <= '9')))
			// Letter or digit
			continue;

		switch (character) {
			case '-':
			case '.':
			case '_':
			case '~':
				// Unreserved
				break;

			case ':':
			case '/':
			case '?':
			case '#':
			case '[':
			case ']':
			case '@':
			case '!':
			case '$':
			case '&':
			case '\'':
			case '(':
			case ')':
			case '*':
			case '+':
			case ',':
			case ';':
			case '=':
				// Reserved
				break;

			case '%':
				// Must be followed by two hexadecimal digits
				for (UInt64 j = i + 1; j <= i + 2; j++) {
					// Check hexadecimal digit
					if ((j >= characters.getCount()) ||
							!(((characters[j] >= '0') && (characters[j] <= '9')) ||
									((characters[j] >= 'A') && (characters[j] <= 'F')) ||
									((characters[j] >= 'a') && (characters[j] <= 'f'))))
						// Not a percent-encoded octet
						return false;
				}
				i += 2;
				break;

			default:
				// Not allowed in a URL
				return false;
		}
	}

	return true;
}

//----------------------------------------------------------------------------------------------------------------------
CString CString::percentEncodedForURLQuery(bool encodePlusCharacter) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	static	const	char					sHexDigits[] = "0123456789ABCDEF";

					CData					utf8Data = getUTF8Data();
					TBuffer<const UInt8>	utf8Buffer = utf8Data.getUInt8Buffer();
					TBuffer<char>			encodedBuffer((CArray::ItemCount) utf8Data.getByteCount() * 3);
					char*					encodedPtr = *encodedBuffer;

	// Encode everything but RFC 3986 unreserved characters (and '+' unless asked)
	for (UInt64 i = 0; i < utf8Buffer.getCount(); i++) {
		// Check character
		UInt8	byte = (*utf8Buffer)[i];
		if (((byte >= 'A') && (byte <= 'Z')) || ((byte >= 'a') && (byte <= 'z')) || ((byte >= '0') && (byte <= '9')) ||
				(byte == '-') || (byte == '.') || (byte == '_') || (byte == '~') || ((byte == '+') &&
				!encodePlusCharacter))
			// As is
			*encodedPtr++ = (char) byte;
		else {
			// Percent encode
			*encodedPtr++ = '%';
			*encodedPtr++ = sHexDigits[byte >> 4];
			*encodedPtr++ = sHexDigits[byte & 0x0F];
		}
	}

	return CString(*encodedBuffer, (Length) (encodedPtr - *encodedBuffer), kEncodingASCII);
}

//----------------------------------------------------------------------------------------------------------------------
TArray<CString> CString::componentsRespectingQuotes(const CString& separator) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	TNArray<CString>	array;

	// Quotes around a string with the separator is not a real separator
	bool	inQuotes = false;
	CString	tempString;
	for (CharIndex i = 0; i < getLength();) {
		// Check what to do
		if (getSubString(i, 1) == mDoubleQuote) {
			// Found quote
			inQuotes = !inQuotes;
			i++;
		} else if (!inQuotes && (getSubString(i).hasPrefix(separator))) {
			// Found separator
			array += tempString;
			tempString = mEmpty;
			i += separator.getLength();
		} else {
			// Found another character
			tempString += getSubString(i, 1);
			i++;
		}
	}
		
	if (!tempString.isEmpty())
		array += tempString;
	
	return array;
}


//----------------------------------------------------------------------------------------------------------------------
void CString::toPascal(UInt8 buffer[], UInt8 bufferByteCount) const
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	::memset(buffer, 0x00, bufferByteCount);

	// Get encoded bytes
	OV<CData>	data = getData(kEncodingMacRoman);
	if (!data.hasValue())
		// Unable to encode
		return;

	// Copy to buffer
	buffer[0] = (UInt8) std::min<UInt64>(data->getByteCount(), bufferByteCount - 1);
	data->copyBytes(&buffer[1], buffer[0]);
}

// MARK: Class methods

//----------------------------------------------------------------------------------------------------------------------
bool CString::compare(const CString& string1, const CString& string2, void* compareToOptions)
//----------------------------------------------------------------------------------------------------------------------
{
	return string1.compareTo(string2, *((CompareToOptions*) compareToOptions));
}

//----------------------------------------------------------------------------------------------------------------------
bool CString::isEmpty(const CString& string, void* userData)
//----------------------------------------------------------------------------------------------------------------------
{
	return string.isEmpty();
}

//----------------------------------------------------------------------------------------------------------------------
bool CString::isNotEmpty(const CString& string, void* userData)
//----------------------------------------------------------------------------------------------------------------------
{
	return !string.isEmpty();
}

//----------------------------------------------------------------------------------------------------------------------
CString CString::capitalizingFirstLetter() const
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	Length	length = getLength();
	if (length == 0)
		// Empty
		return *this;
	else if (length == 1)
		// Single character
		return uppercased();
	else
		// Multiple characters
		return getSubString(0, 1).uppercased() + getSubString(1);
}

//----------------------------------------------------------------------------------------------------------------------
CString CString::removingAllWhitespace() const
//----------------------------------------------------------------------------------------------------------------------
{
	return this->replacingSubStrings(CString::mSpace)
			.replacingSubStrings(CString::mTab)
			.replacingSubStrings(CString::mNewline)
			.replacingSubStrings(CString::mLinefeed);
}

//----------------------------------------------------------------------------------------------------------------------
CString CString::lowercase(const CString* string, void* userData)
//----------------------------------------------------------------------------------------------------------------------
{
	return string->lowercased();
}

//----------------------------------------------------------------------------------------------------------------------
CString CString::uppercase(const CString* string, void* userData)
//----------------------------------------------------------------------------------------------------------------------
{
	return string->uppercased();
}

//----------------------------------------------------------------------------------------------------------------------
CString CString::fromPascal(const CData& data)
//----------------------------------------------------------------------------------------------------------------------
{
	return !data.isEmpty() ?
			CString((const void*) (*data.getUInt8Buffer() + 1),
					std::min<UInt64>(data.getUInt8Buffer()[0], data.getByteCount() - 1), kEncodingMacRoman) :
			mEmpty;
}

//----------------------------------------------------------------------------------------------------------------------
CString CString::make(OSStringType format, ...)
//----------------------------------------------------------------------------------------------------------------------
{
	// Setup
	va_list	args;
	va_start(args, format);

	// Make
	CString	string = make(format, args);

	// Cleanup
	va_end(args);

	return string;
}
