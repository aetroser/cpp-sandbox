// R002.cpp

#include <iostream>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <utility>
#include <random>

namespace
{
	template <typename T>
	concept streamable = requires(std::ostream & os, const T & t) { os << t; };

	struct my_pair
	{
		// ::value put below count due to possibility of wasted space
		int_least32_t	value{};
		size_t			count{};

		[[nodiscard]] friend constexpr bool operator==(const my_pair&, const my_pair&) noexcept = default;
	};

	using u32 = uint32_t;
	using il32 = int_least32_t;
	using v_il32 = std::vector<int_least32_t>;
	using vv_il32 = std::vector<std::vector<int_least32_t>>;

	using v_p = std::vector<my_pair>;

	std::ostream& operator<<(std::ostream& out, const my_pair& mp) {
		return out << '[' << mp.value << ", " << mp.count << ']';
	}

	// Used from previous exercise R001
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

	// Are operator<=> functions by default maybe_unused, what are they even?
	[[nodiscard]] constexpr bool operator==(const v_p& lhs, const v_p& rhs) noexcept
	{
		const size_t size = lhs.size();

		// Comparing running_series of different sizes would not make sense
		// maybe even throwing here would be better?
		if (size != rhs.size())
			return false;

		for (size_t i = 0; i < size; ++i)
			if (lhs[i] != rhs[i])
				return false;
		
		return true;
	}

	struct test
	{
		// Won't be initializing as it can be non-trivial
		// Unless if I were to specify template parameters as trivial
		v_il32 input;
		v_p expected;
	};

	// vector of test<v_il32, v_p> structs of vector of int_least32_t and vector of my_pair structs of int_least32_t and size_t
	using vv_il32_v_p = std::vector<test>;

	[[nodiscard]] [[maybe_unused]] v_p running_series_count(const v_il32& vec)
	{
		v_p running_count{};

		// I initially used two redundant ifs inside the for loop, that could have been merged
		for (const il32 v : vec)
			if (running_count.empty() || running_count.back().value != v)
				running_count.push_back({ v, 1 });
			else
				++running_count.back().count;

		return running_count;
	}

	[[nodiscard]] [[maybe_unused]] std::mt19937& rng()
	{
		static std::mt19937 gen = []
			{
				std::random_device rnd_dev;
				std::seed_seq seq{ rnd_dev(), rnd_dev(), rnd_dev() , rnd_dev() , rnd_dev() , rnd_dev() , rnd_dev() , rnd_dev() };
				return std::mt19937{ seq };
			}();
		return gen;
	}

	template <typename T>
	[[nodiscard]] [[maybe_unused]] T random_range(const T& min, const T& max)
	{
		std::uniform_int_distribution<T> dist(min, max);
		return dist(rng());
	}

	// I did not put the tests vector here, because of [bugprone-throwing-static-initialization]
	/*const std::vector<v_il32> tests = {
		{4, 4, 1, 4, 4, 4},
		{},
		{-1},
		{0, 1, 2, 3, 4, 5, 6, 7, 8, 9},
		{0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9}
	};*/

	// I am not defaulting the arguments, because we want to dispatch that to the functions that actually use the generate_test_cases() func
	[[nodiscard]] [[maybe_unused]] vv_il32 generate_test_cases(const size_t test_count, const size_t max_cases_per_test_count, const il32 case_min_val, const il32 case_max_val)
	{
		vv_il32 tests(test_count);

		for (auto& cases : tests)
		{
			cases.resize(random_range<size_t>(0, max_cases_per_test_count));
			
			// and equivalent using one of std::ranges functions would be std::ranges::generate(cases, [&] { return random_range(case_min_val, case_max_val); });
			for (auto& case_v : cases)
				case_v = random_range(case_min_val, case_max_val);
		}

		return tests;
	}

	// Kind of unfinished, I forgot if I generate random tests, I also need to generate for them the expected outputs of the running_series, so even if running_series_count worked wrong, this would return all tests passed, because the generate_tests function would use the same form of verification
	[[nodiscard]] [[maybe_unused]] int run_tests([[maybe_unused]] const bool generate_tests = false, [[maybe_unused]] const size_t test_count = 0ULL, [[maybe_unused]] const size_t max_cases_per_test_count = 0ULL, [[maybe_unused]] const il32 case_min_val = std::numeric_limits<il32>::min(), [[maybe_unused]] const il32 case_max_val = std::numeric_limits<il32>::max())
	{
		size_t failed{};

		static const vv_il32_v_p tests = {
		{v_il32{4, 4, 1, 4, 4, 4}, v_p{{4, 2}, {1, 1}, {4, 3}}},
		{v_il32{}, v_p{}},
		{v_il32{-1}, v_p{{-1, 1}}},
		{v_il32{0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, v_p{{0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}, {5, 1}, {6, 1}, {7, 1}, {8, 1}, {9, 1}}},
		{v_il32{0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9}, v_p{{0, 2}, {1, 2}, {2, 2}, {3, 2}, {4, 2}, {5, 2}, {6, 2}, {7, 2}, {8, 2}, {9, 2}}}
		};

		if (!generate_tests)
		{
			for (const auto& t : tests)
			{
				const auto result = running_series_count(t.input);
				const bool passed = result == t.expected;

				std::ostream& out = passed ? std::cout : std::cerr;

				if (!passed)
				{
					++failed;
					out << "Test Failed!\n\tinput: ";
				}
				else
					out << "Test Passed!\n\tinput: ";

				out << t.input << "\n\n\tgot: " << result << "\n\texpected: " << t.expected << "\n\n=------------------------------------=\n\n";
			}
		}
		else
		{
			std::cerr << "Cannot generate tests!\n";
		}

		// Doing unsigned - unsigned operation, but I have a guarantee on that failed <= tests.size(), even if failed got somehow change to a number larger than tests.size(), it will just cause an overflow and print out some larger number, it won't cause a crash. Plus the most likely case is that the function will still return a number indicating a failed attempt, of course this should be treated as UB and gotten rid of, but I don't care.
		std::cout << "Tests passed: " << tests.size() - failed << '/' << tests.size() << '\n';

		return failed ? 1 : 0;
	}

}

int main()
{
	return run_tests();
}