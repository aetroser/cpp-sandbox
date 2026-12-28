/**
 * @file      2b.cpp
 * @brief     Informacje o kompilatorze
 *
 * @author    aetroser
 * @date      2026-12-28
 *
 * @copyright Copyright (c) 2026 aetroser
 */

#include <iostream>

// something?
#define TEXT_IMPL(x) #x
#define TEXT(x) TEXT_IMPL(x)

// check compiler and compiler version
#if defined(__clang__)
	#define COMP "CLANG"
	#define COMP_VER TEXT(__clang_major__)
#elif defined(__GNUC__)
	#define COMP "GCC"
	#define COMP_VER TEXT(__GNUC__)
#elif defined(_MSC_VER)
	#define COMP "MSVC"	
	#define COMP_VER TEXT(_MSC_VER)
#endif

// check for <version> or if standard is >= C++20, which guarantees that both <version> and <iomanip> is defined?
#if defined(__has_include)
	#if __has_include(<version>)
		#include <version>
	#endif
	#if __has_include(<iomanip>)
		#include <iomanip>
	#endif
	#if __has_include(<string>)
		#include <string>
	#endif
#elif __cplusplus >= 202002L
	#include <version>
	#include <iomanip>
#endif

// check for <print>
#if defined(__cpp_lib_print)
	#define NEW_PRINT __cpp_lib_print
	#include <print>
#else
	#define NEW_PRINT 0
#endif

// check for concepts, couldn't also __cpp_lib_concepts be used?
#if defined(__cpp_concepts)
#define CONCEPTS __cpp_concepts
#else
#define CONCEPTS 0
#endif

#if defined(__cpp_multidimensional_subscript)
#define MD_SUBSCRIPT __cpp_multidimensional_subscript
#else 
#define MD_SUBSCRIPT 0
#endif

#if defined(__cpp_0o_octals)
#define OO_OCTALS __cpp_0o_octals
#else
#define OO_OCTALS 0
#endif

#if defined(__cpp_designated_initializers)
	#define DSGT_INITIALIZERS __cpp_designated_initializers
#else
	#define DSGT_INITIALIZERS 0
#endif

#if defined(__cpp_generic_lambdas)
#define LAMBDA_AUTOS __cpp_generic_lambdas
#else
#define LAMBDA_AUTOS 0
#endif

#if defined(__cpp_constexpr)
#define CONSTEXPR __cpp_constexpr
#else
#define CONSTEXPR 0
#endif

#if defined(__cpp_lambdas)
#define LAMBDAS __cpp_lambdas
#else
#define LAMBDAS 0
#endif

#if !LAMBDAS && CONSTEXPR && CONCEPTS
constexpr std::string ft_exist(auto v)
{
	return v ? std::to_string(v) : "brak";
}
#elif !LAMBDAS && !CONSTEXPR && CONCEPTS
std::string ft_exist(auto v)
{
	return v ? std::to_string(v) : "brak";
}
#elif !LAMBDAS
std::string ft_exist(int v)
{
	return v ? std::to_string(v) : "brak";
}
#endif

int main()
{
	// constexpr lambdas - 201603L
#if CONSTEXPR >= 201603L && LAMBDAS && LAMBDA_AUTOS
	constexpr auto ft_exist = [](auto v){return v ? std::to_string(v) : "brak";};
#elif LAMBDAS && LAMBDA_AUTOS
	auto ft_exist = [](auto v) {return v ? std::to_string(v) : "brak";};
#elif LAMBDAS
	auto ft_exist = [](int v) {return v ? std::to_string(v) : "brak";};
#endif

#if NEW_PRINT
	std::println("{:<12}{:<12}", "kompilator:", std::string(COMP) + ' ' + COMP_VER);
	std::println("{:<12}{:<12}", "standard:", __cplusplus);
	std::println("{:<12}{:<12}", "concepts:", ft_exist(CONCEPTS));
	std::println("{:<12}{:<12}", "print:", ft_exist(NEW_PRINT));
	std::println("{:<12}{:<12}", "md_subscript:", ft_exist(MD_SUBSCRIPT));
	std::println("{:<12}{:<12}", "0o_octals:", ft_exist(OO_OCTALS));
	std::println("{:<12}{:<12}", "dsgt_inits:", ft_exist(DSGT_INITIALIZERS));
#else
	std::cout << std::left;
	std::cout << std::setw(12) << "kompilator:" << std::setw(12) << std::string(COMP) + ' ' + COMP_VER << '\n';
	std::cout << std::setw(12) << "standard:" << std::setw(12) << __cplusplus << '\n';
	std::cout << std::setw(12) << "concepts:" << std::setw(12) << ft_exist(CONCEPTS) << '\n';
	std::cout << std::setw(12) << "print:" << std::setw(12) << ft_exist(NEW_PRINT) << '\n';
	std::cout << std::setw(12) << "md_subscript:" << std::setw(12) << ft_exist(MD_SUBSCRIPT) << '\n';
	std::cout << std::setw(12) << "0o_octals:" << std::setw(12) << ft_exist(OO_OCTALS) << '\n';
	std::cout << std::setw(12) << "dsgt_inits:" << std::setw(12) << ft_exist(DSGT_INITIALIZERS) << '\n';
#endif

	return 0;
}