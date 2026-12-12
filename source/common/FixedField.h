#pragma once

#include <cstddef>

// Copy a fixed-width field, preserving padding and the full-width case.
// A completely filled field has no terminator. Width may cover a prefix.
template<std::size_t Width, std::size_t N>
void CopyPaddedPrefix(char (&field)[N], const char* text) {
	static_assert(Width <= N);
	std::size_t i = 0;
	for (; i < Width && text[i] != '\0'; ++i)
		field[i] = text[i];
	for (; i < Width; ++i)
		field[i] = '\0';
}

template<std::size_t N>
void CopyPaddedField(char (&field)[N], const char* text) {
	CopyPaddedPrefix<N>(field, text);
}
