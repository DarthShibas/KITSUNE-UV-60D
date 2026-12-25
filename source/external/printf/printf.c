// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 The KITSUNE Project
// Only what this firmware prints: %d %u %o %s %c %%, with a width, a leading 0 and a precision for strings
#include <stdarg.h>
#include <stdint.h>
#include "printf.h"

int sprintf_(char *out, const char *f, ...)
{
	char *d = out, c;
	va_list va;
	va_start(va, f);
	while ((c = *f++)) {
		if (c != '%') { *d++ = c; continue; }
		char t[12], pad = ' ';
		int width = 0, n = 0, prec = -1;
		if (*f == ' ') f++;
		if (*f == '0') pad = '0';
		for (;; f++) {
			c = *f;
			if (c == '.') { prec = width = 0; prec = f[1] - '0'; f++; if (f[1] >= '0' && f[1] <= '9') prec = prec * 10 + *++f - '0'; }
			else if (c >= '0' && c <= '9') width = width * 10 + c - '0';
			else break;
		}
		f++;
		if (c == '%') *d++ = c;
		else if (c == 'c') *d++ = (char)va_arg(va, int);
		else if (c == 's') {
			const char *s = va_arg(va, const char *);
			while (s[n] && n != prec) n++;
			while (width-- > n) *d++ = ' ';
			while (n--) *d++ = *s++;
		} else {
			uint32_t v = va_arg(va, uint32_t);
			const uint32_t base = c == 'o' ? 8 : 10;
			int neg = c == 'd' && (int32_t)v < 0;
			if (neg) v = -v;
			do t[n++] = (char)('0' + v % base); while (v /= base);
			if (neg) { if (pad == '0') { *d++ = '-'; width--; } else t[n++] = '-'; }
			while (width-- > n) *d++ = pad;
			while (n) *d++ = t[--n];
		}
	}
	va_end(va);
	*d = 0;
	return (int)(d - out);
}
