#ifndef CS_EXECUTE_INDIRECT_PATCH_WORD_H
#define CS_EXECUTE_INDIRECT_PATCH_WORD_H

#include "cs_va_translation.h"

// The word the patch pass writes for a token. With a translation table, an address or size the application
// wrote is translated; an address that maps nowhere, and a root descriptor of 0 with or without a table, bind
// the device's null range, which reads zeros and drops writes, so the GPU never reads address 0 or memory the
// application does not own. Tokens 23 and 24 write the address of a word of the sequence's own stream record,
// stream_word_va, and read nothing the application wrote.
uint patch_word(uint token, SrcBuffer src, uint src_offset, Translation table,
		uint64_t null_read_va, uint64_t null_write_va, uint64_t stream_word_va)
{
	if (token == 23u || token == 24u)
		return token == 23u ? uint(stream_word_va & 0xfffffffful) : uint(stream_word_va >> 32);

	uint src_value = src.values[src_offset];
	bool root_read = token == 9u || token == 10u;
	bool root_write = token == 21u || token == 22u;
	bool is_lo = token == 1u || token == 5u || token == 9u || token == 21u;
	bool is_hi = token == 2u || token == 6u || token == 10u || token == 22u;
	bool is_size = token == 3u || token == 7u;
	bool translated = uvec2(table) != uvec2(0);

	if (!(translated ? (is_lo || is_hi || is_size) : (root_read || root_write)))
		return src_value;

	uint va_word = src_offset - (is_hi ? 1u : (is_size ? 2u : 0u));
	uint64_t va = uint64_t(src.values[va_word]) | (uint64_t(src.values[va_word + 1u]) << 32);
	uint64_t host = va;
	uint64_t room = ~0ul;
	bool mapped = !translated || translate_va(table, va, host, room);

	if (!mapped || ((root_read || root_write) && va == 0ul))
		host = root_write ? null_write_va : null_read_va;

	if (is_size)
		return mapped ? uint(min(uint64_t(src_value), room)) : 0u;
	return is_lo ? uint(host & 0xfffffffful) : uint(host >> 32);
}

#endif
