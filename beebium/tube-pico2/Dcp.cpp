/*
 * Dcp.cpp - the Raspberry Pi Pico 2's double-precision coprocessor
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 */

#include "Dcp.hpp"

#include <bit>
#include <cmath>
#include <utility>

static const int BIAS = 1023;
static const int LARGEST_EXPONENT = 2047;
static const int ONE = 62;			/* The bit of a fraction that is worth 1 */
static const int SPARE = 10;			/* The bits below those that a double has */
static const uint64_t FRACTION = (uint64_t(1) << 52) - 1;
static const uint64_t NOT_A_NUMBER = 0x7FF8000000000000;
static const double INTEGER_OFFSET = 4503599627370496.0 + 4294967296.0;	/* 2^52 + 2^32 */

/* The scales of the results that come from the CPU: 1 is this bit */
static const int PRODUCT_ONE = 60;
static const int QUOTIENT_ONE = 57;
static const int ROOT_ONE = 60;

/* Moves right, and keeps in the lowest bit whether any that went were set */
static uint64_t shift_right(uint64_t value, int count)
{
	if (count > 63)
	{
		return value != 0;
	}
	return value >> count | ((value & ((uint64_t(1) << count) - 1)) != 0);
}

/* The smallest numbers, denormals, count as 0 */
Dcp::Number Dcp::unpack(uint64_t bits)
{
	Number number;
	number.is_negative = bits >> 63 != 0;
	number.exponent = bits >> 52 & LARGEST_EXPONENT;
	number.fraction = uint64_t(1) << ONE | (bits & FRACTION) << SPARE;
	number.is_zero = number.exponent == 0;
	number.is_infinite = number.exponent == LARGEST_EXPONENT && (bits & FRACTION) == 0;
	number.is_nan = number.exponent == LARGEST_EXPONENT && (bits & FRACTION) != 0;
	if (number.is_zero)
	{
		number.fraction = 0;
	}
	return number;
}

/* ---- MCRR ---- */

bool Dcp::write(uint32_t operation, uint64_t value)
{
	switch (operation)
	{
		case 0x10:	/* WXUP */
		{
			x_ = unpack(value);
			return true;
		}
		case 0x11:	/* WYUP */
		{
			y_ = unpack(value);
			return true;
		}
		case 0x20:	/* WXMS */
		{
			x_.fraction = value != 0;
			return true;
		}
		case 0x30:	/* WXMO */
		{
			x_.fraction = value | (x_.fraction & 1);
			x_.exponent += y_.exponent - BIAS + ONE - PRODUCT_ONE;
			return true;
		}
		case 0x40:	/* WXDD */
		{
			x_.fraction = value;
			x_.exponent += BIAS - y_.exponent + ONE - QUOTIENT_ONE;
			return true;
		}
		case 0x50:	/* WXDQ */
		{
			x_.fraction = value;
			x_.exponent += ONE - ROOT_ONE;
			return true;
		}
		case 0x60:	/* WXUC */
		case 0x70:	/* WXIC */
		{
			const double number = operation == 0x60 ? double(uint32_t(value)) : double(int32_t(value));
			x_ = unpack(std::bit_cast<uint64_t>(number + INTEGER_OFFSET));
			y_ = unpack(std::bit_cast<uint64_t>(INTEGER_OFFSET));
			return true;
		}
		case 0x80:	/* WXDC */
		{
			converted_ = value;
			x_ = unpack(value);
			y_ = unpack(std::bit_cast<uint64_t>(INTEGER_OFFSET));
			return true;
		}
	}
	return false;
}

/* ---- CDP ---- */

void Dcp::compare()
{
	const auto key = [](const Number &number) { return std::pair(number.is_zero ? -1 : number.exponent, number.fraction); };
	order_ = key(x_) < key(y_) ? -1 : key(x_) > key(y_) ? 1 : 0;
}

/* The result's exponent is the larger one's, and its fraction can be from 0 to nearly 4 */
void Dcp::add(bool subtract)
{
	const Number &large = order_ < 0 ? y_ : x_;
	const Number &small = order_ < 0 ? x_ : y_;
	const bool is_y_negative = y_.is_negative != subtract;
	const uint64_t moved = small.is_zero ? 0 : shift_right(small.fraction, large.exponent - small.exponent);
	const uint64_t total = x_.is_negative == is_y_negative ? large.fraction + moved : large.fraction - moved;
	const int exponent = large.exponent;
	sum_is_negative_ = order_ < 0 ? is_y_negative : x_.is_negative;
	x_.fraction = total;
	x_.exponent = exponent;
}

/* To the nearest that a double can have, and to an even one if there are two */
void Dcp::round()
{
	if (x_.fraction == 0)
	{
		return;
	}
	const int shift = std::countl_zero(x_.fraction) - (63 - ONE);
	x_.fraction = shift < 0 ? shift_right(x_.fraction, -shift) : x_.fraction << shift;
	x_.exponent -= shift;
	const uint64_t half = uint64_t(1) << (SPARE - 1);
	const uint64_t rest = x_.fraction & (2 * half - 1);
	x_.fraction -= rest;
	if (rest > half || (rest == half && (x_.fraction & 2 * half) != 0))
	{
		x_.fraction += 2 * half;
		if (x_.fraction >> (ONE + 1) != 0)
		{
			x_.fraction >>= 1;
			x_.exponent++;
		}
	}
}

/* operation is CDP's first number, then the last register's, then the last number */
bool Dcp::operate(uint32_t operation)
{
	switch (operation)
	{
		case 0x000:	/* INIT */
		{
			*this = Dcp();
			return true;
		}
		case 0x010:	/* ADD0 */
		{
			compare();
			return true;
		}
		case 0x110:	/* ADD1 */
		{
			add(false);
			return true;
		}
		case 0x111:	/* SUB1 */
		{
			add(true);
			return true;
		}
		case 0x210:	/* SQR0 */
		{
			const int exponent = x_.exponent - BIAS;
			x_.fraction <<= exponent & 1;
			x_.exponent = (exponent >> 1) + BIAS;
			return true;
		}
		case 0x801:	/* NRDD */
		{
			round();
			return true;
		}
		case 0x802:	/* NTDC. The reading that follows does this from the number itself */
		{
			return true;
		}
	}
	return false;
}

/* ---- MRRC and MRC ---- */

uint64_t Dcp::pack(bool is_nan, bool is_infinite, bool is_zero, bool is_negative) const
{
	const uint64_t sign = uint64_t(is_negative) << 63;
	if (is_nan)
	{
		return NOT_A_NUMBER;
	}
	if (is_infinite || (!is_zero && x_.exponent >= LARGEST_EXPONENT))
	{
		return sign | uint64_t(LARGEST_EXPONENT) << 52;
	}
	if (is_zero || x_.exponent <= 0)
	{
		return sign;
	}
	return sign | uint64_t(x_.exponent) << 52 | (x_.fraction >> SPARE & FRACTION);
}

uint64_t Dcp::packed_sum(bool subtract) const
{
	const bool is_y_negative = y_.is_negative != subtract;
	const bool are_opposite = x_.is_negative != is_y_negative;
	const bool is_infinite = x_.is_infinite || y_.is_infinite;
	const bool is_zero = x_.fraction == 0;
	const bool is_nan = x_.is_nan || y_.is_nan || (x_.is_infinite && y_.is_infinite && are_opposite);
	/* Exactly 0 is positive, unless both were negative */
	const bool is_negative = is_infinite ? (x_.is_infinite ? x_.is_negative : is_y_negative)
		: is_zero ? x_.is_negative && is_y_negative : sum_is_negative_;
	return pack(is_nan, is_infinite, is_zero, is_negative);
}

/* The nearest integer towards 0, or the nearest there is. NaN gives 0. */
int64_t Dcp::whole(int64_t lowest, int64_t highest) const
{
	const double number = std::trunc(std::bit_cast<double>(converted_));
	return std::isnan(number) ? 0 : number <= double(lowest) ? lowest : number >= double(highest) ? highest : int64_t(number);
}

/* As the CPU has them in its status register: less, equal, not less, cannot be compared */
uint32_t Dcp::comparison() const
{
	if (x_.is_nan || y_.is_nan)
	{
		return 1;
	}
	int order = x_.is_zero && y_.is_zero ? 0 : x_.is_negative != y_.is_negative ? 1 : order_;
	if (x_.is_zero && !y_.is_zero)
	{
		order = y_.is_negative ? 1 : -1;
	}
	else if (x_.is_negative)
	{
		order = -order;
	}
	return order < 0 ? 8 : order == 0 ? 6 : 2;
}

bool Dcp::read(uint32_t operation, uint64_t &value)
{
	const int shift = operation >> 4;
	const bool is_negative = x_.is_negative != y_.is_negative;
	switch (operation & 15)
	{
		case 4:		/* RXMS */
		{
			value = x_.fraction >> shift;
			return true;
		}
		case 5:		/* RYMS */
		{
			value = y_.fraction >> shift;
			return true;
		}
	}
	switch (operation)
	{
		case 0x21:	/* RYMR: 1/Y, where 1 is bit 31, and Y in the same way */
		{
			const uint32_t y = y_.fraction >> 31;
			const uint32_t middle = (y & 0xFF800000) | 0x400000;	/* The table has 256 places, */
			const uint64_t guess = (uint64_t(1) << 62) / middle;
			value = uint64_t(y) << 32 | (guess & 0xFFE00000);	/* and 10 bits in each */
			return true;
		}
		case 0x41:	/* RXMQ: 1/SQR(X), where 1 is bit 31, and X with 1 as bit 30 */
		{
			const uint32_t x = x_.fraction >> 32;
			const uint32_t middle = (x & 0xFF000000) | 0x800000;
			const uint32_t guess = uint32_t(2147483648.0 / std::sqrt(middle / 1073741824.0));
			value = uint64_t(x) << 32 | (guess & 0xFFE00000);
			return true;
		}
		case 0x10:	/* RDDA */
		{
			value = packed_sum(false);
			return true;
		}
		case 0x30:	/* RDDS */
		{
			value = packed_sum(true);
			return true;
		}
		case 0x50:	/* RDDM */
		{
			const bool is_infinite = x_.is_infinite || y_.is_infinite;
			const bool is_zero = x_.is_zero || y_.is_zero;
			value = pack(x_.is_nan || y_.is_nan || (is_infinite && is_zero), is_infinite, is_zero, is_negative);
			return true;
		}
		case 0x70:	/* RDDD */
		{
			const bool is_nan = x_.is_nan || y_.is_nan || (x_.is_infinite && y_.is_infinite) || (x_.is_zero && y_.is_zero);
			value = pack(is_nan, x_.is_infinite || y_.is_zero, x_.is_zero || y_.is_infinite, is_negative);
			return true;
		}
		case 0x90:	/* RDDQ */
		{
			value = pack(x_.is_nan || (x_.is_negative && !x_.is_zero), x_.is_infinite, x_.is_zero, x_.is_negative);
			return true;
		}
	}
	return false;
}

bool Dcp::execute(uint32_t first, uint32_t second, uint32_t &low, uint32_t &high, uint32_t &flags)
{
	if ((second >> 8 & 15) != 4)
	{
		return false;
	}
	if ((first & 0xFFF0) == 0xEC40)
	{
		return write(second & 0xFF, uint64_t(high) << 32 | low);
	}
	if ((first & 0xFFF0) == 0xEC50)
	{
		uint64_t value = 0;
		const bool is_known = read(second & 0xFF, value);
		low = uint32_t(value);
		high = uint32_t(value >> 32);
		return is_known;
	}
	if ((first & 0xFF0F) != 0xEE00)
	{
		return false;
	}
	const uint32_t number = second >> 5 & 7;
	if ((second & 0x10) == 0)
	{
		return operate((first & 0xF0) << 4 | (second & 15) << 4 | number);
	}
	switch ((first & 0xF0) << 4 | (second & 15) << 4 | number)
	{
		case 0x101:	/* RCMP */
		{
			flags = comparison();
			low = flags << 28;
			return true;
		}
		case 0x130:	/* RDIC */
		{
			low = uint32_t(whole(INT32_MIN, INT32_MAX));
			return true;
		}
		case 0x131:	/* RDUC */
		{
			low = uint32_t(whole(0, UINT32_MAX));
			return true;
		}
	}
	return false;
}
