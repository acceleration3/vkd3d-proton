#ifndef CS_VA_TRANSLATION_H
#define CS_VA_TRANSLATION_H

struct TranslationRange
{
	uint64_t guest;
	uint64_t bytes;
	uint64_t host;
};

layout(buffer_reference, std430, buffer_reference_align = 8) readonly buffer Translation {
	uint count;
	uint pad;
	TranslationRange ranges[];
};

// The device address an application address maps to and the bytes left in its range, or false for an
// address outside every range.
bool translate_va(Translation table, uint64_t va, out uint64_t host, out uint64_t room)
{
	uint lo_index = 0u;
	uint hi_index = table.count;
	while (lo_index < hi_index)
	{
		uint mid = (lo_index + hi_index) >> 1u;
		if (table.ranges[mid].guest <= va)
			lo_index = mid + 1u;
		else
			hi_index = mid;
	}

	host = 0ul;
	room = 0ul;
	if (lo_index == 0u)
		return false;

	TranslationRange range = table.ranges[lo_index - 1u];
	uint64_t into = va - range.guest;
	if (into >= range.bytes)
		return false;

	host = range.host + into;
	room = range.bytes - into;
	return true;
}

#endif
