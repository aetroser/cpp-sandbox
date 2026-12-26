// R001.cpp

#include <algorithm>
#include <iostream>
#include <vector>
#include <optional>
#include <cstdint>
#include <cstddef>

namespace
{
	template <typename T>
	concept streamable = requires(std::ostream & os, const T & t) { os << t; };

	// I wonder how I could do this with a template that does either floating-point types or integer types, with a minimum size requirement of 64-bits
	struct seq_info
	{
		size_t	count	{};
		int64_t sum		{};
		int64_t	min		{};
		int64_t	max		{};
	};

	// Can be defaulted, since C++20?
	constexpr bool operator==(const seq_info& lhs, const seq_info& rhs) noexcept
	{
		return lhs.sum == rhs.sum && lhs.min == rhs.min && lhs.max == rhs.max && lhs.count == rhs.count;
	}

	template <streamable T>
	std::ostream& operator<<(std::ostream& out, const std::vector<T>& vec)
	{
		if (vec.empty()) return out << "[]";

		out << '[' << vec[0];
		for (size_t i = 1; i < vec.size(); ++i)
			out << ' ' << vec[i];
		out << ']';

		return out;
	}

	std::ostream& operator<<(std::ostream& out, const seq_info& seq)
	{
		out << '[' << seq.count << ", " << seq.sum << ", " << seq.min << ", " << seq.max << ']';
		return out;
	}

	struct test_case
	{
		std::vector<int_least32_t>	input		{};
		std::optional<seq_info>		expected	{};
	};

	const std::vector<test_case> tests{
		{{-5, -2, -9}, seq_info{3, -16, -9, -2}},
		{{1000000000, 1000000000, 1000000000}, seq_info{3, 3000000000, 1000000000, 1000000000}},
		{{}, std::nullopt},
	};

	// implementation specifies range of -1e9 through 1e9, so we want at least 32-bits
	std::optional<seq_info> check_sequence(const std::vector<int_least32_t>& seq)
	{
		if (seq.empty())
			return std::nullopt;

		seq_info running_seq{seq.size(), 0, seq[0], seq[0]};

		for (const auto elem : seq) {
			running_seq.sum += elem;
			running_seq.min = std::min<int64_t>(elem, running_seq.min);
			running_seq.max = std::max<int64_t>(elem, running_seq.max);
		}

		return running_seq;
	}

	int run_tests()
	{
		size_t failed{};

		const auto print_result = [](std::ostream& out, const std::optional<seq_info>& seq_result)
			{
				if (seq_result)
					out << *seq_result;
				else
					out << "[EMPTY]";
			};

		for (const auto& [input, expected] : tests)
		{
			const auto check = check_sequence(input);
			const bool passed = check == expected;

			std::ostream& out = passed ? std::cout : std::cerr;

			out << (passed ? "Test Passed!" : "Test Failed!") << "\n\tinput: " << input << "\n\n\tgot: ";
			print_result(out, check);

			out << "\n\texpected: ";
			print_result(out, expected);
			out << '\n';

			if (!passed)
				++failed;
		}

		std::cout << "\nTests passed: " << tests.size() - failed << '/' << tests.size() << '\n';

		return failed ? 1 : 0;

		/*for (const auto& [input, expected] : tests) {
			const auto check = check_sequence(input);

			if (check != expected)
			{
				++failed;
				std::cerr << "Test Failed!\n\tinput: " << input << "\n\n\tgot: " << check.value() << "\n\texpected: " << expected.value() << '\n';
			}

			if (!check.has_value() && !expected.has_value())
				std::cout << "Test Passed!\n\tinput: " << input << "\n\n\tgot: [EMPTY]\n\texpected: [EMPTY]\n";
			else
				std::cout << "Test Passed!\n\tinput: " << input << "\n\n\tgot: " << check.value() << "\n\texpected: " << expected.value() << '\n';
		}

		std::cout << "\nTests passed: " << tests.size() - failed << '/' << tests.size() << '\n';

		if (!failed)
			return 0;

		return -1;*/
	}
}

int main()
{
	return run_tests();
}
