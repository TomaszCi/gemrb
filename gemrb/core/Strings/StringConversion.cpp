// SPDX-FileCopyrightText: 2022 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "StringConversion.h"

#ifdef USE_BLOOD
	#include "gemrb_blood.h"
#else
	#include "Iconv.h"
#endif
#include "Interface.h"

#include "Logging/Logging.h"

namespace GemRB {

#ifdef USE_BLOOD
static const uint8_t* Bytes(const void* data)
{
	return static_cast<const uint8_t*>(data);
}

// the output needs more room than usual if the encoding has a byte order mark or shift sequences
constexpr int64_t BUFFER_TOO_SMALL = -3;

// a trap in Blood returns 0, like an empty text
static bool ConversionFailed(int64_t result)
{
	return result < 0 || (result == 0 && blood_last_trap_code() != 0);
}

static const char* ConversionError(int64_t result)
{
	switch (result) {
		case -1:
			return "unknown encoding";
		case -2:
			return "malformed text";
		default:
			return blood_last_trap_msg();
	}
}
#endif

static String StringFromEncodedData(const void* inptr, size_t length, const std::string& encoding)
{
	if (!inptr || length == 0) {
		return u"";
	}

#ifdef USE_BLOOD
	std::u16string buffer(length, u'\0');
	int64_t ret;
	while ((ret = gemrb_blood_decode(Bytes(encoding.data()), encoding.size(), Bytes(inptr), length,
					 reinterpret_cast<uint16_t*>(&buffer[0]), buffer.size())) == BUFFER_TOO_SMALL) {
		buffer.resize(buffer.size() * 2);
	}
	if (ConversionFailed(ret)) {
		Log(ERROR, "String", "Failed to convert string from {} to UTF-16: {}", encoding, ConversionError(ret));
		return u"";
	}
	buffer.resize(ret);
#else
	iconv_t cd = nullptr;
	// Must check since UTF-16 may fall back to UTF-16BE, even if platform is LE
	if (IsBigEndian()) {
		cd = iconv_open("UTF-16BE", encoding.c_str());
	} else {
		cd = iconv_open("UTF-16LE", encoding.c_str());
	}

	if (cd == (iconv_t) -1) {
		Log(ERROR, "String", "iconv_open(UTF-16, {}) failed with error: {}", encoding, strerror(errno));
		return u"";
	}

	std::u16string buffer(length, u'\0');
	auto outBuf = reinterpret_cast<char*>(const_cast<char16_t*>(buffer.data()));
	const char* in = static_cast<const char*>(inptr);

	size_t outLen = length * sizeof(char16_t);
	size_t ret = portableIconv(cd, &in, &length, &outBuf, &outLen);
	iconv_close(cd);

	if (ret == static_cast<size_t>(-1)) {
		Log(ERROR, "String", "iconv failed to convert string from {} to UTF-16 with error: {}", encoding, strerror(errno));
		return u"";
	}

	if (outLen) {
		buffer.resize(buffer.size() - (outLen / sizeof(char16_t)));
	}
#endif

	return buffer;
}

#ifndef USE_BLOOD
template<typename VIEW>
String StringFromEncodedView(const VIEW& view, const EncodingStruct& encoding)
{
	return StringFromEncodedData(view.c_str(), view.length() * sizeof(typename VIEW::value_type), encoding.encoding);
}
#endif

String StringFromEncodedView(const StringView& view, const EncodingStruct& encoding)
{
	return StringFromEncodedData(view.c_str(), view.length(), encoding.encoding);
}

String StringFromASCII(const StringView& asciiview)
{
	static const EncodingStruct enc { "ASCII", false, false, false };
	return StringFromEncodedView(asciiview, enc);
}

String StringFromTLK(const StringView& tlkview)
{
#ifdef USE_BLOOD
	return StringFromEncodedView(tlkview, core->TLKEncoding);
#else
	const EncodingStruct& encoding = core->TLKEncoding;
	if (encoding.widechar) {
		const wchar_t* str = reinterpret_cast<const wchar_t*>(tlkview.c_str());
		size_t len = tlkview.length() / sizeof(wchar_t);
		StringViewImp<const wchar_t> wideView(str, len);
		return StringFromEncodedView(wideView, core->TLKEncoding);
	} else {
		return StringFromEncodedView(tlkview, core->TLKEncoding);
	}
#endif
}

String StringFromUtf8(const StringView& utf8view)
{
	static const EncodingStruct enc { "UTF-8", false, true, false };
	return StringFromEncodedView(utf8view, enc);
}

String StringFromUtf8(const char* data)
{
	return StringFromUtf8(StringView(data));
}

std::string RecodedStringFromWideStringBytes(const char16_t* bytes, size_t bytesLength, const std::string& encoding)
{
	if (bytesLength == 0) {
		return "";
	}

#ifdef USE_BLOOD
	std::string buffer(bytesLength * 2, '\0');
	int64_t ret;
	while ((ret = gemrb_blood_encode(Bytes(encoding.data()), encoding.size(), reinterpret_cast<const uint16_t*>(bytes),
					 bytesLength / sizeof(char16_t), reinterpret_cast<uint8_t*>(&buffer[0]), buffer.size())) == BUFFER_TOO_SMALL) {
		buffer.resize(buffer.size() * 2);
	}
	if (ConversionFailed(ret)) {
		Log(ERROR, "String", "Failed to convert string from UTF-16 to {}: {}", encoding, ConversionError(ret));
		return "";
	}
	buffer.resize(ret);
#else
	char* in = reinterpret_cast<char*>(const_cast<char16_t*>(bytes));

	iconv_t cd = nullptr;
	if (IsBigEndian()) {
		cd = iconv_open(encoding.c_str(), "UTF-16BE");
	} else {
		cd = iconv_open(encoding.c_str(), "UTF-16LE");
	}

	size_t outLen = bytesLength * 2;
	size_t outLenLeft = outLen;
	std::string buffer(outLen, '\0');
	auto outBuf = const_cast<char*>(buffer.data());

	size_t ret = portableIconv(cd, &in, &bytesLength, &outBuf, &outLenLeft);
	iconv_close(cd);

	if (ret == static_cast<size_t>(-1)) {
		Log(ERROR, "String", "iconv failed to convert string a string from UTF-16 to {} with error: {}", encoding, strerror(errno));
		return "";
	}

	buffer.resize(buffer.length() - outLenLeft);
#endif

	return buffer;
}

static std::string RecodedStringFromString(const String& string, const std::string& encoding)
{
	return RecodedStringFromWideStringBytes(string.c_str(), string.length() * sizeof(char16_t), encoding);
}

std::string MBStringFromString(const String& string)
{
	auto newString = RecodedStringFromString(string, "UTF-8");

	auto zero = newString.find('\0');
	if (zero != decltype(newString)::npos) {
		newString.resize(zero);
	}

	return newString;
}

std::string TLKStringFromString(const String& string)
{
	auto newString = RecodedStringFromString(string, core->TLKEncoding.encoding);

	auto zero = newString.find('\0');
	if (zero != decltype(newString)::npos) {
		newString.resize(zero);
	}

	return newString;
}

}
