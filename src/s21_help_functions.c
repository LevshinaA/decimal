#include "s21_decimal.h"

bool _get_bit_int(unsigned int num, int pos) { return (num >> pos) & 1; }

void _right_shift(s21_decimal_alt *alt) {
  for (int i = 0; i < 191; i++) alt->bits[i] = alt->bits[i + 1];
  alt->bits[191] = 0;
}

void _left_shift(s21_decimal_alt *alt) {
  for (int i = 191; i > 0; i--) alt->bits[i] = alt->bits[i - 1];
  alt->bits[0] = 0;
}

bool _get_sign_std(s21_decimal dec) { return _get_bit_int(dec.bits[3], 31); }

int _get_exp_std(s21_decimal dec) { return (dec.bits[3] % 2147483648) >> 16; }

void _null_decimal_alt(s21_decimal_alt *alt) {
  alt->sign = 0;
  alt->exp = 0;
  for (int i = 0; i < 192; i++) alt->bits[i] = 0;
}

void _init_decimal(s21_decimal *decimal) {
  for (int i = 0; i < 4; i++) {
    decimal->bits[i] = 0;
  }
}

bool _compare_bits(s21_decimal_alt alt1, s21_decimal_alt alt2) {
  int i = 191;
  while (i >= 0 && alt1.bits[i] == alt2.bits[i]) {
    i--;
  }
  return i == -1 ? 1 : alt1.bits[i];
}

bool _is_null(s21_decimal_alt alt) {
  bool result = 0;
  for (int i = 0; i < 192; i++) result += alt.bits[i];
  return !result;
}

int _last_bit(s21_decimal_alt alt) {
  int i = -1;
  if (!_is_null(alt)) {
    for (i = 191; i >= 0; i--)
      if (alt.bits[i] == 1) break;
  }
  return i;
}

void _align(s21_decimal_alt *alt_value_1, s21_decimal_alt *alt_value_2) {
  if (!_is_null(*alt_value_1) && !_is_null(*alt_value_2)) {
    int l1 = _last_bit(*alt_value_1);
    int l2 = _last_bit(*alt_value_2);
    while (_last_bit(*alt_value_1) != _last_bit(*alt_value_2))
      if (_compare_bits(*alt_value_1, *alt_value_2))
        _left_shift(alt_value_2);
      else
        _left_shift(alt_value_1);
    if (!_compare_bits(*alt_value_1, *alt_value_2)) _left_shift(alt_value_1);
    if (alt_value_1->bits[0] == 0 && alt_value_2->bits[0] == 0 &&
        _last_bit(*alt_value_1) > l1 && _last_bit(*alt_value_2) > l2) {
      _right_shift(alt_value_1);
      _right_shift(alt_value_2);
    }
  }
}

void _truncate_alt(s21_decimal_alt *alt_value) {
  while (alt_value->exp > 0) _div_by_ten(alt_value);
}

int _sub_alt(s21_decimal_alt alt_value_1, s21_decimal_alt alt_value_2,
             s21_decimal_alt *alt_result) {
  int return_code = 0;
  bool t_bit = 0;
  for (int i = 0; i < 192; i++) {
    alt_result->bits[i] = alt_value_1.bits[i] ^ alt_value_2.bits[i] ^ t_bit;
    if (alt_value_1.bits[i] == 0 && alt_value_2.bits[i] == 1)
      t_bit = 1;
    else if (alt_value_1.bits[i] == 1 && alt_value_2.bits[i] == 0)
      t_bit = 0;
  }
  return return_code;
}

void _rescale(s21_decimal *value_1, s21_decimal *value_2) {
  s21_decimal_alt alt_value_1 = _convert_std_to_alt(*value_1);
  s21_decimal_alt alt_value_2 = _convert_std_to_alt(*value_2);
  _rescale_alt(&alt_value_1, &alt_value_2);
  *value_1 = _convert_alt_to_std(alt_value_1);
  *value_2 = _convert_alt_to_std(alt_value_2);
}

void _rescale_alt(s21_decimal_alt *alt_value_1, s21_decimal_alt *alt_value_2) {
  s21_decimal_alt ten;
  _null_decimal_alt(&ten);
  ten.bits[1] = 1;
  ten.bits[3] = 1;
  if (!_is_null(*alt_value_1) && !_is_null(*alt_value_2)) {
    if (alt_value_1->exp > alt_value_2->exp) {
      int exp_dif = alt_value_1->exp - alt_value_2->exp;
      for (int i = 0; i < exp_dif; i++)
        _mul_alt(*alt_value_2, ten, alt_value_2);
      if (_last_bit(*alt_value_2) > 95) {
        _rescale_alt_to_smaller(alt_value_1, alt_value_2);
      }
      alt_value_2->exp = alt_value_1->exp;
    } else if (alt_value_2->exp > alt_value_1->exp) {
      _rescale_alt(alt_value_2, alt_value_1);
    }
  } else if (_is_null(*alt_value_1)) {
    alt_value_1->exp = alt_value_2->exp;
  } else {
    alt_value_2->exp = alt_value_1->exp;
  }
}

void _rescale_alt_to_smaller(s21_decimal_alt *alt_value_1,
                             s21_decimal_alt *alt_value_2) {
  int mod1 = 0, mod2 = 0;
  while (_last_bit(*alt_value_2) > 95) {
    mod1 = _div_by_ten(alt_value_1);
    mod2 = _div_by_ten(alt_value_2);
  }
  _bank_rounding(alt_value_1, mod1);
  _bank_rounding(alt_value_2, mod2);
  if (_last_bit(*alt_value_2) > 95) {
    mod1 = _div_by_ten(alt_value_1);
    mod2 = _div_by_ten(alt_value_2);
    _bank_rounding(alt_value_1, mod1);
    _bank_rounding(alt_value_2, mod2);
  }
}

void _rescale_alt_to_zero(s21_decimal_alt *alt_value_1,
                          s21_decimal_alt *alt_value_2) {
  s21_decimal_alt ten;
  _null_decimal_alt(&ten);
  ten.bits[1] = 1;
  ten.bits[3] = 1;
  if (alt_value_1->exp > alt_value_2->exp) {
    alt_value_1->exp -= alt_value_2->exp;
    alt_value_2->exp = 0;
    while (alt_value_1->exp != 0) {
      alt_value_1->exp--;
      _mul_alt(*alt_value_2, ten, alt_value_2);
    }
  } else {
    alt_value_2->exp -= alt_value_1->exp;
    alt_value_1->exp = 0;
    while (alt_value_2->exp != 0) {
      alt_value_2->exp--;
      _mul_alt(*alt_value_1, ten, alt_value_1);
    }
  }
}

int _mul_alt(s21_decimal_alt alt_value_1, s21_decimal_alt alt_value_2,
             s21_decimal_alt *alt_result) {
  int return_code = 0;
  _null_decimal_alt(alt_result);
  if (!_is_null(alt_value_1) && !(_is_null(alt_value_2))) {
    for (int i = 0; i < 192; i++) {
      if (alt_value_2.bits[i] == 1)
        _add_alt(*alt_result, alt_value_1, alt_result);
      _left_shift(&alt_value_1);
    }
    alt_result->exp = alt_value_1.exp + alt_value_2.exp;
    alt_result->sign = alt_value_1.sign ^ alt_value_2.sign;
    if (_last_bit(*alt_result) > 95 || alt_result->exp > 28) {
      int mod = 0;
      while (alt_result->exp > 0 &&
             (_last_bit(*alt_result) > 95 || alt_result->exp > 28)) {
        if (alt_result->exp == 0) break;
        mod = _div_by_ten(alt_result);
      }
      if (alt_result->exp > 0)
        _bank_rounding(alt_result, mod);
      else
        return_code = 1;
    }
    if (_is_null(*alt_result)) return_code = 2;
  }
  return return_code;
}

int _mod_alt(s21_decimal_alt alt_value_1, s21_decimal_alt alt_value_2,
             s21_decimal_alt *alt_result) {
  int return_code = 0;
  bool sign = alt_value_1.sign;
  alt_value_1.sign = 0;
  alt_value_2.sign = 0;
  s21_decimal_alt factor;
  _div_alt(alt_value_1, alt_value_2, &factor);
  _truncate_alt(&factor);
  _mul_alt(alt_value_2, factor, &factor);
  _rescale_alt(&alt_value_1, &factor);
  _sub_alt(alt_value_1, factor, alt_result);
  alt_result->exp = factor.exp;
  if (_last_bit(*alt_result) > 95) _truncate_alt(alt_result);
  if (_last_bit(*alt_result) > 95) return_code = 1;
  alt_result->sign = sign;
  return return_code;
}

int _div_alt(s21_decimal_alt alt_value_1, s21_decimal_alt alt_value_2,
             s21_decimal_alt *alt_result) {
  s21_decimal_alt ten;
  _null_decimal_alt(&ten);
  ten.bits[1] = 1;
  ten.bits[3] = 1;
  _null_decimal_alt(alt_result);
  int return_code = 0;
  bool sign = alt_value_1.sign ^ alt_value_2.sign;
  alt_value_1.sign = 0;
  alt_value_2.sign = 0;

  _rescale_alt_to_zero(&alt_value_1, &alt_value_2);
  s21_decimal_alt modulo;
  _null_decimal_alt(&modulo);
  modulo = _div_with_modulo(alt_value_1, alt_value_2, &alt_value_1);
  int exp = 0;
  int status = 0;
  while (!_is_null(alt_value_1) || !_is_null(modulo)) {
    exp++;
    _mul_alt(modulo, ten, &modulo);
    _mul_alt(*alt_result, ten, alt_result);
    status = _add_alt(*alt_result, alt_value_1, alt_result);
    modulo = _div_with_modulo(modulo, alt_value_2, &alt_value_1);
    if (status == 1) break;
  }
  int mod;
  if (status == 1) {
    mod = _div_by_ten(alt_result);
    while (_last_bit(*alt_result) > 95 && exp > 0) {
      mod = _div_by_ten(alt_result);
      exp--;
    }
    _bank_rounding(alt_result, mod);
    exp--;
  }
  alt_result->exp = exp - 1;
  mod = 10;
  while (alt_result->exp > 28) mod = _div_by_ten(alt_result);
  if (_is_null(*alt_result))
    return_code = 2;
  else if (mod != 10)
    _bank_rounding(alt_result, mod);
  if (_last_bit(*alt_result) > 95) return_code = 1;
  alt_result->sign = sign;
  return return_code;
}

s21_decimal_alt _div_with_modulo(s21_decimal_alt alt_value_1,
                                 s21_decimal_alt alt_value_2,
                                 s21_decimal_alt *alt_result) {
  int denominator_left_bit = _last_bit(alt_value_2);
  s21_decimal_alt modulo;
  _null_decimal_alt(&modulo);
  _null_decimal_alt(alt_result);
  if (_compare_bits(alt_value_1, alt_value_2)) {
    _align(&alt_value_1, &alt_value_2);
  }
  for (int i = 0; i < 191; i++) {
    if (_compare_bits(alt_value_1, alt_value_2)) {
      _sub_alt(alt_value_1, alt_value_2, &alt_value_1);
      alt_result->bits[0] = 1;
    }
    if (_last_bit(alt_value_2) <= denominator_left_bit) break;
    if (_last_bit(alt_value_2) > denominator_left_bit)
      _right_shift(&alt_value_2);
    _left_shift(alt_result);
  }
  return alt_value_1;
}

int _add_alt(s21_decimal_alt alt_value_1, s21_decimal_alt alt_value_2,
             s21_decimal_alt *alt_result) {
  int return_code = 0;
  bool t_bit = 0;
  _null_decimal_alt(alt_result);
  for (int i = 0; i < 192; i++) {
    alt_result->bits[i] = (alt_value_1.bits[i] ^ alt_value_2.bits[i]) ^ t_bit;
    if ((alt_value_1.bits[i] & alt_value_2.bits[i]) ||
        (alt_value_1.bits[i] & t_bit) || (alt_value_2.bits[i] & t_bit))
      t_bit = 1;
    else
      t_bit = 0;
  }
  alt_result->exp = alt_value_1.exp;
  alt_result->sign = alt_value_1.sign;
  if (_last_bit(*alt_result) > 95) {
    if (alt_result->exp <= 0) {
      return_code = 1;
    } else {
      int mod = _div_by_ten(alt_result);
      _bank_rounding(alt_result, mod);
    }
  }
  return return_code;
}

int _div_by_ten(s21_decimal_alt *alt) {
  s21_decimal_alt result;
  _null_decimal_alt(&result);
  int exp = alt->exp;
  int sign = alt->sign;
  result.sign = 0;
  result.exp = 0;
  s21_decimal_alt ten;
  _null_decimal_alt(&ten);
  ten.bits[1] = 1;
  ten.bits[3] = 1;
  s21_decimal_alt modulo = _div_with_modulo(*alt, ten, alt);
  int res = _convert_alt_to_std(modulo).bits[0];
  alt->exp = exp - 1;
  alt->sign = sign;
  return res;
}

void _bank_rounding(s21_decimal_alt *alt, int mod) {
  if ((mod == 5 && alt->bits[0]) || mod > 5) {
    s21_decimal_alt one;
    _null_decimal_alt(&one);
    one.bits[0] = 1;
    one.exp = alt->exp;
    one.sign = alt->sign;
    _add_alt(*alt, one, alt);
    if (_last_bit(*alt) > 95) {
      _sub_alt(*alt, one, alt);
      mod = _div_by_ten(alt);
      _bank_rounding(alt, mod);
    }
  }
}

s21_decimal_alt _convert_std_to_alt(s21_decimal std) {
  s21_decimal_alt alt;
  _null_decimal_alt(&alt);
  alt.sign = _get_sign_std(std);
  alt.exp = _get_exp_std(std);
  int i = 0;
  for (int j = 0; j < 3; j++) {
    for (int k = 0; k < 32; k++) alt.bits[i++] = _get_bit_int(std.bits[j], k);
  }
  return alt;
}

s21_decimal _convert_alt_to_std(s21_decimal_alt alt) {
  s21_decimal std;
  _init_decimal(&std);
  int k = 95;
  for (int i = 2; i >= 0; i--)
    for (int j = 31; j >= 0; j--)
      std.bits[i] = (std.bits[i] << 1) + alt.bits[k--];
  std.bits[3] = alt.sign;
  std.bits[3] <<= 7;
  k = 128;
  for (int i = 7; i >= 0; i--) {
    std.bits[3] <<= 1;
    if (alt.exp >= k) {
      alt.exp -= k;
      std.bits[3]++;
    }
    k >>= 1;
  }
  std.bits[3] <<= 16;
  return std;
}

s21_decimal _convert_int_to_std(unsigned long int number) {
  s21_decimal decimal;
  _init_decimal(&decimal);
  s21_decimal_alt alt_decimal;
  alt_decimal = _convert_int_to_alt(number);
  decimal = _convert_alt_to_std(alt_decimal);
  return decimal;
}

s21_decimal_alt _convert_int_to_alt(unsigned long int number) {
  s21_decimal_alt alt;
  _null_decimal_alt(&alt);
  int i = 0;
  while (number >= 1) {
    if (number % 2 == 1) {
      alt.bits[i] = 1;
    }
    i++;
    number /= 2;
  }
  return alt;
}
