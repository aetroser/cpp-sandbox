#include <iostream>
#include <stdio.h>
#include <string>

namespace
{
	template <typename T>
	constexpr auto print_type()
	{
		constexpr std::string_view prefix = "type_name<";
		constexpr std::string_view suffix = ">(void)";
#ifdef _MSC_VER
		std::string_view f = __FUNCSIG__;
#else
		std::string_view f = __PRETTY_FUNCTION__;
#endif
		f.remove_prefix(f.find(prefix) + prefix.size());
		f.remove_suffix(f.size() - f.rfind(suffix));
		return f;
	}
}

int main([[maybe_unused]] int argc, char** argv)
{
	std::cout << "__cplusplus: " << __cplusplus << print_type<decltype(__cplusplus)>() << '\n';

#ifdef _MSVC_LANG
	std::cout << "_MSVC_LANG: " << _MSVC_LANG << print_type<decltype(_MSVC_LANG)>() << '\n';
#endif
#if __cplusplus >= 202302L
	std::cout << "C++23 or later\n";
#elif __cplusplus >= 202002L
	std::cout << "C++20\n";
#elif __cplusplus >= 201703L
	std::cout << "C++17\n";
#elif __cplusplus >= 201402L
	std::cout << "C++14\n";
#elif __cplusplus >= 201103L
	std::cout << "C++11\n";
#else
	std::cout << "Legacy macro value or pre-C++11 mode; inspect compiler flags\n";
#endif

	std::cout << "Testing:\n";

	for (size_t i = 0; i < static_cast<size_t>(argc); ++i)
		std::cout << argv[i] << '\n';

	return 0;
}
