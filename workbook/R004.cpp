// R004.cpp

#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <random>

namespace
{
	template <typename T>
	using entry = std::pair<T, bool>;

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
	[[nodiscard]] [[maybe_unused]] T random_range(const T& min = std::numeric_limits<T>::min(), const T& max = std::numeric_limits<T>::max())
	{
		if constexpr (std::is_same_v<T, bool>)
		{
			if (min == max) return min;
			std::bernoulli_distribution dist(0.5);
			return dist(rng());
		}
		else
		{
			std::uniform_int_distribution<T> dist(min, max);
			return dist(rng());
		}
	}

	template <typename T>
	void fill_vector_randomly(std::vector<entry<T>>& v, const size_t max)
	{
		v.clear();
		const auto new_size = random_range<size_t>(0, max);
		v.reserve(new_size);

		for (size_t i = 0; i < new_size; ++i)
			v.emplace_back(random_range<T>(0, 1 << 16), random_range<bool>());
	}

	template <typename T>
	[[maybe_unused]] size_t remove_invalid_entries(std::vector<entry<T>>& v)
	{
		size_t size = v.size();
	
		if (size == 0)
			return 0;
		
		std::vector<entry<T>> t;
		t.reserve(v.capacity());

		size_t j = 0;
		for (size_t i = 0; i < size; ++i)
		{
			if (v[i].second)
			{
				t.emplace_back(v[i]);
				++j;
			}
		}
	
		v.swap(t);

		return size - j;
	}
}

int main()
{
	constexpr size_t default_max_size{ 200000 };
	std::vector<entry<int32_t>> vec;

	fill_vector_randomly(vec, default_max_size);
	const size_t prev_size = vec.size();

	std::cout << "Entries before removal: " << vec.size() << '\n';

	remove_invalid_entries(vec);
	
	std::cout << "Entries after removal: " << vec.size() << '\n';
	std::cout << "Loss approx. " << std::setprecision(4) << static_cast<double>(prev_size - vec.size()) / static_cast<double>(prev_size) * 100 << "%\n";

	return 0;
}