/**
 * @file      kelvin.cpp
 * @brief     has conversion function (celsius -> kelvin)
 *
 * @author    aetroser
 * @date      2026-12-31
 *
 * @copyright Copyright (c) 2026 aetroser
 */

 // Without the namespace, the linker would issue an error, stating there are duplicate definitions of int convert(int)
namespace kelvin
{
	int convert(int celsius)
	{
		return celsius + 273;
	}
}