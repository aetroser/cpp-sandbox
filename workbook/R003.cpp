// R003.cpp

#include <iostream>
#include <string>
#include <array>
#include <string_view>
#include <optional>
#include <cstdint>

namespace
{
	using namespace std::string_view_literals;

	using i32 = int32_t;
	using i64 = int_least64_t;

	constexpr size_t max_size_bytes{ 64 };

	constexpr std::array<i64, 10> powers_of_ten{
		1,
		10,
		100,
		1000,
		10000,
		100000,
		1000000,
		10000000,
		100000000,
		1000000000
	};

	std::optional<i32> string_to_i32(std::string_view input)
	{
		const size_t size = input.size();
		i64	output{};
		i64 sign{1};
		size_t start{};

		if (size > max_size_bytes || input.empty())
			return std::nullopt;

		if (input[0] == '-')
		{
			sign = -1;
			start = 1;
		}

		if (start == size)
			return std::nullopt;

		for (size_t i = start; i < size; ++i)
		{
			const size_t exponent = size - 1 - i;

			if (input[i] < '0' || input[i] > '9')
				return std::nullopt;

			if (input[i] == '0')
				continue;

			// exponent >= 10: 10^10 Will exceed i32 anyway, this is preferable to continuing and letting UB happen
			// Needs to be after the second if it wasn't leading zeroes would also cause std::nullopt to be returned
			if (exponent >= 10)
				return std::nullopt;

			// A lookup table could be better, as pow doesn't guarantee exact integer results when cast
			// Previous had: ... * static_cast<i64>(pow(10, exponent));
			output += static_cast<i64>(input[i] - '0') * powers_of_ten[exponent];
		}

		output *= sign;

		if (output < INT32_MIN || output > INT32_MAX)
			return std::nullopt;

		return static_cast<i32>(output);
	}

	constexpr std::array<std::string_view, 7> tests{
		"007"sv,
		"-000000000000000002147483648"sv,
		"2147483648"sv,
		"12x"sv,
		"+3"sv,
		"-0"sv,
		"100000000000000000000000000000"sv
	};
}

int main()
{
	for (auto sv : tests)
	{
		const auto result = string_to_i32(sv);
		std::cout << '"' << sv << "\"\t->\t";
		if (result.has_value())
			std::cout << result.value() << '\n';
		else
			std::cout << "null\n";
	}

	return 0;
}