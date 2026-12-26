/**
 * @file      5a.cpp
 * @brief     TODO: slowo jako liczba
 *
 * @author    aetroser
 * @date      2026-12-26
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <iostream>
#include <cstdint>
#include <charconv>
#include <string_view>
#include <system_error>

namespace
{
	void show(std::string_view word)
	{
		static constexpr size_t buf_size{ 128 };
		
		if (word.data() == nullptr)
			return;

		std::cout << "Read: " << word << "\n\n";

		const size_t size{ word.size() };
		const char* first{ word.data() };
		const char* last{ first + size };
		uint64_t from_v{};

		char buf[buf_size]{};
		char* buf_first{ buf };
		char* buf_last{ buf + buf_size };

		const std::from_chars_result from_res{ std::from_chars(first, last, from_v, 36) };

		if (from_res.ec != std::errc())
		{
			std::cout << "\tinitial conversion: " << std::make_error_code(from_res.ec).message() << '\n';
			return;
		}

		if (from_res.ptr != last)
		{
			std::cout << "\tCannot proceed due to fragmented input\n";
			return;
		}

		std::cout << "\tDecimal: " << from_v << '\n';

		const std::to_chars_result to_res{ std::to_chars(buf_first, buf_last, from_v, 36) };

		if (to_res.ec != std::errc())
		{
			std::cout << "\tsecondary conversion: " << std::make_error_code(to_res.ec).message() << '\n';
			return;
		}
		
		std::cout << "\tRe-entered: " << std::string_view(buf, to_res.ptr - buf) << '\n';
	}
}

int main()
{
	show("ala ma kota");

	return 0;
}