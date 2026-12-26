/**
 * @file      0.cpp
 * @brief     TODO: Wyswietlanie trojkata
 *
 * @author    aetroser
 * @date      2026-12-26
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <iostream>
#include <cstdint>

int main()
{
	constexpr size_t rows{ 32 };
	constexpr size_t size{ sizeof(uint64_t) * 8 };
	uint64_t mask{ 1ULL << size / 2 };

	for (size_t i = 0; i < rows; ++i)
	{
		for (size_t j = 0; j < size; ++j)
			std::cout << (mask & (1ULL << (size - 1 - j)) ? '#' : '_');
		mask = (mask >> 1) ^ (mask | (mask << 1));
		std::cout << '\n';
	}

	return 0;
}

