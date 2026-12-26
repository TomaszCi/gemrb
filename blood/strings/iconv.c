// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include <errno.h>
#include <iconv.h>
#include <stddef.h>
#include <stdint.h>

// Number of bytes written, or -1 for an unknown encoding, -2 for malformed input and -3 if out is too small.
int64_t gemrb_strings_iconv(const char* to, const char* from, const uint8_t* in, size_t inLeft, uint8_t* out, size_t outSize)
{
	iconv_t cd = iconv_open(to, from);
	if (cd == (iconv_t) -1) return -1;

	char* inPos = (char*) in;
	char* outPos = (char*) out;
	size_t outLeft = outSize;
	size_t ret = iconv(cd, &inPos, &inLeft, &outPos, &outLeft);
	// the end of the text: writes a character that iconv held back, and the closing shift sequence
	if (ret != (size_t) -1) ret = iconv(cd, NULL, NULL, &outPos, &outLeft);
	const int error = errno;
	iconv_close(cd);

	if (ret == (size_t) -1) return error == E2BIG ? -3 : -2;
	return (int64_t) (outSize - outLeft);
}
