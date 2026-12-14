/*
 * (c) Проект "SimStr", Александр Орефков orefkov@gmail.com
 * ver. 2.2.3
 */

#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint16_t simpleUnicodeUpper(uint16_t c);
uint16_t simpleUnicodeLower(uint16_t c);
/*
 * @ru simpleUnicodeFold выполняет только simple (один-к-одному) case folding:
 *  многобуквенные записи CaseFolding.txt (U+FB00 "ﬀ" -> "ff", U+00DF "ß" -> "ss",
 *  U+0130 "İ" -> "i" + U+0307) таблицей не покрываются, поэтому при регистронезависимом
 *  сравнении "ﬀ" != "ff" и "ß" != "ss". Полное (full) case folding модулем не поддерживается.
 * @en simpleUnicodeFold performs simple (one-to-one) case folding only: multi-character
 *  CaseFolding.txt entries (U+FB00 "ﬀ" -> "ff", U+00DF "ß" -> "ss",
 *  U+0130 "İ" -> "i" + U+0307) are not covered by the fold table, so case-insensitively
 *  "ﬀ" != "ff" and "ß" != "ss". Full case folding is out of scope of this module.
 */
uint16_t simpleUnicodeFold(uint16_t c);
uint16_t simpleUnicodeTitle(uint16_t c);
/*
 * @ru Если символ не раскладывается (ASCII или идентичная запись таблицы), возвращает сам символ,
 *  *l = 0, *p = nullptr - «оставить исходный символ». Иначе возвращает первый символ разложения,
 *  *l - число замещающих кодовых единиц, *p указывает на них.
 * @en If the character does not unfold (ASCII or an identity table entry), returns the character
 *  itself with *l = 0 and *p = nullptr ("keep the original character"). Otherwise returns the first
 *  replacement code unit, *l is the number of replacement code units, *p points to them.
 */
uint16_t simpleUnicodeUnacc(uint16_t c, uint16_t** p, int* l);

#ifdef __cplusplus
}
#endif
