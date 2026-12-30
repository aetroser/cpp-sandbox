/**
 * @file      fahrenheit.cpp
 * @brief     has conversion function (celsius -> fahrenheit)
 *
 * @author    aetroser
 * @date      2026-12-31
 *
 * @copyright Copyright (c) 2026 aetroser
 */

// Without the namespace, the linker would issue an error, stating there are duplicate definitions of int convert(int)
namespace fahrenheit
{
	int convert(int celsius)
	{
		return celsius * 9 / 5 + 32;
	}
}