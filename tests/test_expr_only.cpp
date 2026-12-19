/*
 * ver. 2.2.4
 * (c) Проект "SimStr", Александр Орефков orefkov@gmail.com
 * Тесты simstr
 * (c) Project "SimStr", Aleksandr Orefkov orefkov@gmail.com
 * Test of simstr
 */

#include "../include/simstr/sstring.h"
#include "../include/simstr/simple_unicode.h"
#include <gtest/gtest.h>
#include <format>
#include <list>
#include <array>
#include <vector>

using namespace std::literals;

namespace simstr::tests {

TEST(StrExpr, Empty) {
    std::string testa = eea;
    EXPECT_EQ(testa, "");

    std::u8string testb = eeb;
    EXPECT_EQ(testb, u8"");

    std::u16string testu = eeu;
    EXPECT_EQ(testu, u"");

    std::u32string testuu = eeuu;
    EXPECT_EQ(testuu, U"");

    std::wstring testw = eew;
    EXPECT_EQ(testw, L"");
}

TEST(StrExpr, OpPlusChar) {
    std::string testa = "test"_ss + 'a';
    EXPECT_EQ(testa, "testa");
    testa += +testa + u8'b';
    EXPECT_EQ(testa, "testatestab");

    std::u8string testb = u8"test"_ss + u8'a';
    EXPECT_EQ(testb, u8"testa");
#ifdef _WIN32
    std::wstring testw = L"test"_ss + u'a' + L'b';
    EXPECT_EQ(testw, L"testab");

    std::u16string testu = +u"test"sv + L'a';
    EXPECT_EQ(testu, u"testa");
#else
    std::wstring testw = L"test"_ss + U'a' + U'b';
    EXPECT_EQ(testw, L"testab");

    std::u32string testu = U"test"_ss + L'a';
    EXPECT_EQ(testu, U"testa");
#endif
}

TEST(StrExpr, Spaces) {
    std::string testa = "abc" + e_spca<10>() + "cde";
    EXPECT_EQ(testa, "abc          cde");

    std::u16string testu = u"abc" + e_c(10, u'_') + u"cde";
    EXPECT_EQ(testu, u"abc__________cde");
}

TEST(StrExpr, PlusString) {
    std::string t = "aa"_ss + "bb"s;
    EXPECT_EQ(t, "aabb");
    const std::string add = "bb";
    std::string r = add + "aa"_ss;
    EXPECT_EQ(r, "bbaa");

}

TEST(StrExpr, Repeat) {
    std::string testa = "abc";
    testa = e_repeat(+testa + " " + 10 + "s.", 3);
    EXPECT_EQ(testa, "abc 10s.abc 10s.abc 10s.");
    std::wstring testw = L"abc";
    testw += L" " + e_repeat(+testw + L" " + 10 + L"s.", 3);
    EXPECT_EQ(testw, L"abc abc 10s.abc 10s.abc 10s.");
}

TEST(StrExpr, OpPlusDifferentTypes) {
    std::string testa = "test"_ss + u8"test";
    EXPECT_EQ(testa, "testtest");

    std::u8string testb = "test"_ss + u8"test";
    EXPECT_EQ(testb, u8"testtest");
#ifdef _WIN32
    std::wstring testw = L"test"_ss + u"test";
    EXPECT_EQ(testw, L"testtest");

    std::u16string testu = +u"test"sv + L"test";
    EXPECT_EQ(testu, u"testtest");
#else
    std::wstring testw = L"test"_ss + U"test";
    EXPECT_EQ(testw, L"testtest");

    std::u32string testu = U"test"_ss + L"test";
    EXPECT_EQ(testu, U"testtest");
#endif
}

TEST(StrExpr, AddNumber) {
    std::string testa = "test"_ss + 10;
    EXPECT_EQ(testa, "test10");

    std::u8string testb = u8"test"_ss + 10;
    EXPECT_EQ(testb, u8"test10");

    std::u16string testu = u"test"_ss + 10;
    EXPECT_EQ(testu, u"test10");

    std::u32string testuu = U"test"_ss + 10;
    EXPECT_EQ(testuu, U"test10");

    std::wstring testw = L"test"_ss + 10;
    EXPECT_EQ(testw, L"test10");
}
TEST(StrExpr, Choice) {
    std::string testa = "t = " + e_choice(true, "test", "t") + " " + 10 + e_if(true, " from "_ss + 20);
    EXPECT_EQ(testa, "t = test 10 from 20");
    testa = "t = " + e_choice(false, "test", "t") + " " + 10 + e_if(false, " from "_ss + 20);
    EXPECT_EQ(testa, "t = t 10");
}

TEST(StrExpr, Fill) {
    std::string testa = "t = " + e_fill_left(+"test"s, 10);
    EXPECT_EQ(testa, "t =       test");
    testa = "t = " + e_fill_right(+"test"s, 10, '-');
    EXPECT_EQ(testa, "t = test------");

    std::u16string testu = u"t = " + e_fill_left(e_repl(u"test"sv, u"t", u"--"), 10);
    EXPECT_EQ(testu, u"t =     --es--");
}

TEST(StrExpr, Join) {
    std::vector<ssa> lst = {"abc", "def", "ghi"};
    std::string testa = "/" + e_join(lst, "-") + "/";
    EXPECT_EQ(testa, "/abc-def-ghi/");

    std::vector<std::u16string_view> ulst = {u"abc", u"def", u"ghi"};
    std::u16string testu = u"/" + e_join(ulst, u"-") + u"/";
    EXPECT_EQ(testu, u"/abc-def-ghi/");

    std::list<std::wstring> wlst = {L"abc", L"def", L"ghi"};
    std::wstring testw = L"/" + e_join(wlst, L"-") + L"/" + e_join(wlst, L"++");
    EXPECT_EQ(testw, L"/abc-def-ghi/abc++def++ghi");
}

TEST(StrExpr, Replace) {
    std::string testa = e_repl("test"_ss, "t"sv, "-|-"s) + 10;
    EXPECT_EQ(testa, "-|-es-|-10");
    testa = e_repl("aaaaaaaaaaaaaaaa", "a", "bb");
    EXPECT_EQ(testa, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");

    testa = e_repl("aaaaaaaaaaaaaaaa"_ss, "a", "") + "-";
    EXPECT_EQ(testa, "-");

    testa = e_repl("aaaaaaaaaaaaaaaaaad"_ss, "a", "bb");
    EXPECT_EQ(testa, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbd");
    testa = e_repl(testa, "bb", "a");
    EXPECT_EQ(testa, "aaaaaaaaaaaaaaaaaad");

    std::u8string testb = e_repl(u8"test"sv, u8"t", u8"-|-") + 10;
    EXPECT_EQ(testb, u8"-|-es-|-10");

    std::u16string testu = e_repl(u"test"sv, u"t", u"-|-") + 10;
    EXPECT_EQ(testu, u"-|-es-|-10");

    std::u32string testuu = e_repl(U"test"sv, U"t", U"-|-") + 10;
    EXPECT_EQ(testuu, U"-|-es-|-10");

    std::wstring testw = e_repl(L"test"s, L"t", L"-|-") + 10;
    EXPECT_EQ(testw, L"-|-es-|-10");
}

size_t find_pos_str(const std::string& src, std::string_view name) {
    return src.find("\n- " + std::string(name) + " -\n");
}

size_t find_pos_exp(const std::string&  src, ssa name) {
    return src.find("\n- " + name + " -\n");
}

TEST(StrExpr, FindConcatThree) {
    std::string src = "sdfsdf\n- testtest -\nsfrgdgfsg";
    EXPECT_EQ(find_pos_str(src, "testtest"sv), 6);
    EXPECT_EQ(find_pos_exp(src, "testtest"sv), 6);
}

std::string buildTypeNameStr(std::string_view type_name, size_t prec, size_t scale) {
    std::string res{type_name};
    if (prec) {
        res += "(" + std::to_string(prec);
        if (scale) {
            res += "," + std::to_string(scale);
        }
        res += ")";
    }
    return res;
}

std::string buildTypeNameExp(std::string_view type_name, size_t prec, size_t scale) {
    if (prec) {
        return type_name + "("_ss + prec + e_if(scale, ","_ss + scale) + ")";
    }
    return std::string{type_name};
}

TEST(StrExpr, MultiConcat) {
    EXPECT_EQ(buildTypeNameStr("integer", 0, 0), "integer");
    EXPECT_EQ(buildTypeNameStr("numeric", 10, 2), "numeric(10,2)");
    EXPECT_EQ(buildTypeNameExp("integer", 0, 0), "integer");
    EXPECT_EQ(buildTypeNameExp("numeric", 10, 2), "numeric(10,2)");
}

int split_and_calc_total_str(std::string_view numbers, std::string_view delimiter) {
    int total = 0;
    for (size_t start = 0; start < numbers.length(); ) {
        int delim = numbers.find(delimiter, start);
        if (delim == std::string::npos) {
            delim = numbers.size();
        }
        std::string part{numbers.substr(start, delim - start)};
        total += std::strtol(part.c_str(), nullptr, 0);
        start = delim + delimiter.length();
    }
    return total;
}

int split_and_calc_total_sim(ssa numbers, ssa delimiter) {
    int total = 0;
    for (auto splitter = numbers.splitter(delimiter); !splitter.is_done();) {
        total += splitter.next().as_int<int>();
    }
    return total;
}

TEST(StrExpr, SplitCalcTotal) {
    const char NUMBER_LIST[] = "1-!- 2-!-   3-!- 4 -!- 5-!- 6  -!- 7-!-  -8-!- 0xaF-!-   15-!- 010"; // 218
    const char delim[] = "-!-";
    EXPECT_EQ(split_and_calc_total_str(NUMBER_LIST, delim), 218);
    EXPECT_EQ(split_and_calc_total_sim(NUMBER_LIST, delim), 218);
}

TEST(StrExpr, StdToSimplestr) {
    std::string test = "   sdfsg   ";
    std::string_view res = ssa{test}.trimmed();
    EXPECT_EQ(res, "sdfsg");

    size_t fnd = test.find(" " + std::string{res});
    EXPECT_EQ(fnd, 2);
}

TEST(StrExpr, StrChange) {
    {
        std::string str = "test";
        EXPECT_EQ(str::change(str, 1, 2, "new val"_ss + 10), "tnew val10t");
    }
    {
        std::string str = "test";
        EXPECT_EQ(str::change(str, 0, 0, "new val"_ss + 10), "new val10test");
    }
    {
        std::string str = "test";
        EXPECT_EQ(str::change(str, 100, 100, u8"new val"_ss + 10), "testnew val10");
    }
    {
        std::string str = "test";
        EXPECT_EQ(str |= u8"new val"_ss + 10, "testnew val10");
    }
    {
        std::string str = "test";
        EXPECT_EQ(str ^= u8"new val"_ss + 10, "new val10test");
    }
}

TEST(StrExpr, StrReplace) {
    {
        std::string src = "-aaaaaaaaaaaaaaaa--";
        EXPECT_EQ(str::replace(src, "a", "aa"), "-aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa--");
        EXPECT_EQ(str::replace(src, "aa", "b"), "-bbbbbbbbbbbbbbbb--");
        EXPECT_EQ(str::replace(src, "b", ""_ss), "---");
    }
    {
        std::string src = "-aaaaaaaaaaaaaaaaaa--";
        EXPECT_EQ(str::replace(src, "a", "aa"), "-aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa--");
    }
    {
        std::string src = "-aaaaaaaaaaaaaaaa--";
        EXPECT_EQ(str::replace(src, "a", "a"_ss + "a"), "-aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa--");
        EXPECT_EQ(str::replace(src, "aa", eea + "b"), "-bbbbbbbbbbbbbbbb--");
        EXPECT_EQ(str::replace(src, "b", eea), "---");
    }
    {
        std::u16string src = u"-aaaaaaaaaaaaaaaa--";
        EXPECT_EQ(str::replace(src, u"a", u"vv", 5, 3), u"-aaaavvvvvvaaaaaaaaa--");
    }
    {
        std::u16string src = u"-aaaaaaaaaaaaaaaa--";
        EXPECT_EQ(str::replace(src, u"a", u"vv"_ss + 10, 5, 3), u"-aaaavv10vv10vv10aaaaaaaaa--");
    }
    {
        std::u32string a = U"<" + e_repl(U"test"sv, U"t", U"a" + e_repl(U"test"s, U"es", U"se")) + U">";
        EXPECT_EQ(a, U"<atsetesatset>");
    }
    {
        std::string a = u8"<" + e_repl("test"sv, "t", u8"a" + e_repl("test"s, "es", "se")) + ">";
        EXPECT_EQ(a, "<atsetesatset>");
    }
}

TEST(StrExpr, Concat) {
    std::string tt;
    std::string c = e_concat(eea + "," + " ", u8"bb", tt, 1, e_if(true, "--"), e_hex<HexFlags::Short>(16), 1.2);
    EXPECT_EQ(c, "bb, , 1, --, 0x10, 1.2");

    std::string_view text = "testes";
    int count = 10;
    std::string t = e_concat("", text, " = ", count, " times.");
    EXPECT_EQ(t, "testes = 10 times.");
}

TEST(StrExpr, Subst) {
    const auto ttt = "test"_ss;
    int ii = 3;
    std::string t = e_subst("Test {{--}} {}=, {}", ttt, ii);
    EXPECT_EQ(t, "Test {--} test=, 3");
    t = e_subst("Test {2}={1}, {2}, {1}", "test", 2);
    EXPECT_EQ(t, "Test 2=test, 2, test");

    std::u16string u16t = e_subst(u"Test {}={}, {}", u"test", 2, u"test"sv);
    EXPECT_EQ(u16t, u"Test test=2, test");
}

TEST(StrExpr, VSubst) {
    const auto ttt = "test"_ss;
    int ii = 3;
    auto pattern = "Test {{--}} {}=, {}"_ss;
    std::string t = e_vsubst(pattern, ttt, ii);
    EXPECT_EQ(t, "Test {--} test=, 3");
    t = e_vsubst("{1}-{1}-{1}-{1}-{1}-{1}-{1}-{1}"_ss, "abc");
    EXPECT_EQ(t, "abc-abc-abc-abc-abc-abc-abc-abc");
}

TEST(StrExpr, EInt) {
    std::string kk = eea + e_int<10, f::c | f::w<10> | f::f<'_'> | f::sp>(123);
    EXPECT_EQ(kk, "___+123___");
    std::u16string uk = eeu + e_int<2, f::p>(123);
    EXPECT_EQ(uk, u"0b1111011");

    kk = eea + e_int<2, f::p | f::w<11> | f::z>(123);
    std::string kf = std::format("{:#011b}", 123);

    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::p | f::w<11> | f::z>(-123);
    kf = std::format("{:#011b}", -123);
    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::p | f::w<11> | f::z | f::sp>(123);
    kf = std::format("{:+#011b}", 123);
    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::p | f::w<11> | f::z | f::sp>(-123);
    kf = std::format("{:+#011b}", -123);
    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::p | f::w<11> | f::z | f::ss>(123);
    kf = std::format("{: #011b}", 123);
    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::p | f::w<11> | f::z | f::ss>(-123);
    kf = std::format("{: #011b}", -123);
    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::w<11> | f::r | f::f<'_'>| f::ss>(-123);
    kf = std::format("{:_> 11b}", -123);
    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::w<11> | f::r | f::f<'_'>| f::ss>(123);
    kf = std::format("{:_> 11b}", 123);
    EXPECT_EQ(kk, kf);

    kk = eea + e_int<2, f::p | f::w<11> | f::r | f::f<'_'>| f::ss>(123);
    kf = std::format("{:_> #11b}", 123);
    EXPECT_EQ(kk, kf);

    std::string s = eea + e_int<2>(-5);
    EXPECT_EQ(s, "-101");

    //EXPECT_EQ(kk, "0b001111011");
    //std::cout << std::format("'{:+#011b}'\n", 123);

    //std::cout << std::format("'{:+#011b}'\n", -123);
    //EXPECT_EQ(kk, std::format("{:#011b}", -123));

    std::u32string uu = eeuu + e_int<16, f::wp | f::p | f::u | f::z/* | f::r*/>(123, 9);
    EXPECT_EQ(uu, U"0x000007B");
}

TEST(StrExpr, EIntFmt) {
    std::string test = "'0x"_ss + 10 / 0x16E08_fmt + "' " + 10 / 0x11'8EF5f_fmt;
    EXPECT_EQ(test, "'0x0000000A' _______A");
    test = 100 / 0x2a010_fmt;
    EXPECT_EQ(test, "0b01100100");
}

TEST(StrExpr, ChangeCase) {
    std::string res = e_ascii_upper("teSt");
    EXPECT_EQ(res, "TEST");
    res = "/" + e_ascii_lower(res) + "/";
    EXPECT_EQ(res, "/test/");

    EXPECT_EQ(str::make_ascii_upper(res), "/TEST/");

    str::make_ascii_lower(res, 1, 3);
    EXPECT_EQ(res, "/teST/");

    std::wstring wres = e_ascii_lower(L"TeSt"_ss);
    EXPECT_EQ(wres, L"test");

    std::u16string ures = u"/test/";
    EXPECT_EQ(str::make_ascii_upper(ures), u"/TEST/");

    str::make_ascii_lower(ures, 1, 3);
    EXPECT_EQ(ures, u"/teST/");
}

TEST(StrExpr, StripPrefixSuffix) {
    const ssa from = "begin--end";
    EXPECT_EQ(*from.strip_prefix("begin"), "--end");
    EXPECT_FALSE(from.strip_prefix("sd").has_value());
    EXPECT_EQ(*from.strip_suffix_ia("End"), "begin--");
    EXPECT_FALSE(from.strip_suffix("sd").has_value());
}

TEST(StrExpr, TrimPrefixSuffix) {
    const ssa from = "beginbegin--end";
    EXPECT_EQ(from.trimmed_prefix("begin"), "--end");
    EXPECT_EQ(from.trimmed_prefix("begin", 1), "begin--end");
    EXPECT_EQ(from.trimmed_prefix("sd"), from);
    EXPECT_EQ(from.trimmed_suffix_ia("End"), "beginbegin--");
    EXPECT_EQ(from.trimmed_suffix("sd"), from);
}

TEST(StrExpr, StartWithAnd) {
    EXPECT_TRUE("begin --end"_ss.starts_with_and_ws("begin"));
    EXPECT_FALSE("beginn --end"_ss.starts_with_and_ws("begin"));
    EXPECT_TRUE("BegiN\t--end"_ss.starts_with_ia_and_ws("begin"_ss));
    EXPECT_TRUE("begin[ --end"_ss.starts_with_and_oneof("begin", "/*[]"));
    EXPECT_TRUE("Begin[ --end"_ss.starts_with_ia_and_oneof("begin", "/*[]"_ss));
}

TEST(SimStr, Get) {
    ssa testa{"test"};
    EXPECT_EQ(testa.slice(1, to_end), "est");
    EXPECT_EQ(testa.slice(1, 2), "es");
    EXPECT_EQ(testa.slice(1, from_end(1)), "es");
    EXPECT_EQ(testa.slice(1, from_end(10)), "");
    EXPECT_EQ(testa.slice(from_end(3), from_end(1)), "es");
    EXPECT_EQ(testa.slice(1, from_begin(3)), "es");

    ssu testu{u"test"};
    EXPECT_EQ(testu.slice(1, to_end), u"est");
    EXPECT_EQ(testu.slice(1, 2), u"es");
    EXPECT_EQ(testu.slice(from_end(3), from_end(1)), u"es");

    ssw testw{L"test"};
    EXPECT_EQ(testw.slice(1, to_end), L"est");
    EXPECT_EQ(testw.slice(1, 2), L"es");
    EXPECT_EQ(testw.slice(from_end(3), from_end(1)), L"es");
}

TEST(SimStr, SliceFind) {
    ssa test{"abc def"};
    EXPECT_EQ(test.slice(begin_or_all{stra{"c "}}, to_end), "c def");
    EXPECT_EQ(test.slice(end_or_all{"c "}, to_end), "def");
    test = "-abc -abcFound";
    EXPECT_EQ(test.slice(begin_or_all{"abc", 0, 1}, to_end), "abcFound");
    EXPECT_EQ(test.slice(end_or_all{"abc", 0, 1}, to_end), "Found");
    EXPECT_EQ(test.slice(begin_or_all{"abc", 2}, to_end), "abcFound");
    EXPECT_EQ(test.slice(end_or_all{"abc", 2}, to_end), "Found");
    EXPECT_EQ(test.slice(begin_or_all{"abc", 2, 1}, to_end), "-abc -abcFound");
    EXPECT_EQ(test.slice(end_or_all{"abc", 2, 1}, to_end), "-abc -abcFound");
    EXPECT_EQ(test.slice(end_last_or_all{"abc", 0, 1}, to_end), " -abcFound");

    EXPECT_EQ(test.suffix("ou"_eoa), "nd");
    EXPECT_EQ(test.suffix(begin_or_all{"-ab", 0, 1}), "-abcFound");

    EXPECT_EQ(test.prefix("ou"_eoa), "-abc -abcFou");
    EXPECT_EQ(test.prefix(begin_or_all{"-ab", 0, 1}), "-abc ");
}

TEST(SimStr, BeforeAfter) {
    {
        auto [before, after, f] = "value=text"_ss.before_and_after("="_boe);
        EXPECT_TRUE(before == "value" && after == "text" && f != str::npos);
    }
    {
        auto [before, after, f] = "value=text"_ss.before_and_after("="_eoe);
        EXPECT_TRUE(before == "value=" && after == "text" && f != str::npos);
    }
    {
        auto [before, after, f] = "=text"_ss.before_and_after("="_boe);
        EXPECT_TRUE(before == "" && after == "text" && f != str::npos);
    }
    {
        auto [before, after, f] = "value="_ss.before_and_after("="_boe);
        EXPECT_TRUE(before == "value" && after == "" && f != str::npos);
    }
    {
        auto [before, after, f] = "value text1 text2 text3"_ss.before_and_after(" "_bloe);
        EXPECT_TRUE(before == "value text1 text2" && after == "text3" && f != str::npos);
    }
    {
        auto [before, after, f] = "value text"_ss.before_and_after("="_boe);
        EXPECT_TRUE(before == "" && after == "value text" && f == str::npos);
    }
    {
        auto [before, after, f] = "value text"_ss.before_and_after("="_boa);
        EXPECT_TRUE(before == "value text" && after == "" && f == str::npos);
    }
}


TEST(SimStrExpr, IntConvertPrefixNoDigits) {
    {
        auto [v, ec, len] = int_convert::to_integer<char, unsigned>("0x", 2);
        EXPECT_EQ(ec, IntConvertResult::NotNumber);
    }
    {
        char hx[2] = {'0', 'x'}; // non null-terminated source
        auto [v, ec, len] = int_convert::to_integer<char, unsigned>(hx, 2);
        EXPECT_EQ(ec, IntConvertResult::NotNumber);
    }
    {
        char bn[2] = {'0', 'b'};
        auto [v, ec, len] = int_convert::to_integer<char, int, unsigned(-1)>(bn, 2);
        EXPECT_EQ(ec, IntConvertResult::NotNumber);
    }
    {
        char only[1] = {'-'};
        auto [v, ec, len] = int_convert::to_integer<char, int>(only, 1);
        EXPECT_EQ(ec, IntConvertResult::NotNumber);
    }
}

TEST(SimStrExpr, IntConvertMaxValues) {
    {
        auto [v, ec, len] = int_convert::to_integer<char, unsigned>("4294967295", 10);
        EXPECT_EQ(ec, IntConvertResult::Success);
        EXPECT_EQ(v, 4294967295u);
    }
    {
        auto [v, ec, len] = int_convert::to_integer<char, unsigned>("4294967296", 10);
        EXPECT_EQ(ec, IntConvertResult::Overflow);
    }
    {
        auto [v, ec, len] = int_convert::to_integer<char, uint64_t>("18446744073709551615", 20);
        EXPECT_EQ(ec, IntConvertResult::Success);
        EXPECT_EQ(v, 18446744073709551615ull);
    }
    {
        auto [v, ec, len] = int_convert::to_integer<char, int>("-2147483648", 11);
        EXPECT_EQ(ec, IntConvertResult::Success);
        EXPECT_EQ(v, -2147483647 - 1);
    }
}

TEST(SimStr, VFormatNTruncate) {
    lstringa<64> s;
    s.vformat_n(3, "{}", "abcdefgh");
    EXPECT_EQ(s, "abc");
    EXPECT_EQ(std::char_traits<char>::length(s.c_str()), 3u);
    s.vformat_n(0, "{}", "abcdefgh");
    EXPECT_EQ(s.length(), 0u);
    EXPECT_EQ(s, "");
    s = "X";
    s.append_vformatted_n(3, "{}", "abcdef");
    EXPECT_EQ(s, "Xabc");
    s.vformat_n(5, "{}={}+{}", 12, 34, 56);
    EXPECT_EQ(s, "12=34");
    EXPECT_EQ(std::char_traits<char>::length(s.c_str()), 5u);
}

TEST(SimStr, JoinEmptyElements) {
    lstringa<100> buffer;
    buffer = e_join(std::vector<ssa>{"", "a"}, "<>");
    EXPECT_EQ(buffer, "<>a");
    buffer = e_join(std::vector<ssa>{"", ""}, "<>");
    EXPECT_EQ(buffer, "<>");
    buffer = e_join(std::vector<ssa>{"a", ""}, "<>");
    EXPECT_EQ(buffer, "a<>");
    buffer = e_join(std::vector<ssa>{"", "a", ""}, "<>");
    EXPECT_EQ(buffer, "<>a<>");
    buffer = e_join<true>(std::vector<ssa>{"", "a"}, "<>");
    EXPECT_EQ(buffer, "<>a<>");
    buffer = e_join<false, true>(std::vector<ssa>{"", "a", ""}, "<>");
    EXPECT_EQ(buffer, "a");
}

TEST(SimStr, TrimmedEmptyPattern) {
    lstringa<32> t("xxx");
    EXPECT_EQ(t.trimmed_prefix_iu(""_ss), "xxx");
    EXPECT_EQ(t.trimmed_prefix_iu(""_ss, 5), "xxx");
    EXPECT_EQ(t.trimmed_suffix_iu(""_ss), "xxx");
}

TEST(SimStr, LStrReserveKeepsTerminator) {
    // MSVC 14.44-preview (19.44.35207) ICE C1001 on default lstringa with a 40-char literal; explicit local size works around it
    lstringa<64> s("0123456789012345678901234567890123456789");
    s.reserve(s.length() + 100);
    EXPECT_EQ(s.length(), 40u);
    EXPECT_EQ(std::char_traits<char>::length(s.c_str()), 40u);
    EXPECT_EQ(s, "0123456789012345678901234567890123456789");
}

TEST(SimStr, CompareIUU32ExactBuffers) {
    const char32_t b1[3] = {U'A', U'b', U'C'};
    const char32_t b2[3] = {U'a', U'B', U'c'};
    EXPECT_EQ(unicode_traits<char32_t>::compareiu(b1, 3, b2, 3), 0);
    EXPECT_EQ(unicode_traits<char32_t>::compareiu(b1, 3, b2, 2), 1);
    EXPECT_EQ(unicode_traits<char32_t>::compareiu(b2, 2, b1, 3), -1);
}

TEST(SimStr, FoldDotlessI) {
    // The fold table maps U+0131 (dotless i) to ASCII i; case-insensitive UTF-8 compare/hash must agree.
    // NB: simple_str::equal_iu short-circuits on differing code-unit lengths, so test through the traits.
    EXPECT_EQ(simpleUnicodeFold(0x0131), 0x0069);
    EXPECT_EQ(unicode_traits<char>::compareiu("\u0131", 2, "I", 1), 0);
    EXPECT_EQ(unicode_traits<char>::compareiu("I", 1, "\u0131", 2), 0);
    EXPECT_EQ(unicode_traits<char>::hashiu("\u0131", 2), unicode_traits<char>::hashiu("I", 1));
}

TEST(SimStr, HashStrMapClearSharedKeys) {
    hashStrMap<char, int> m;
    const std::string k1 = "a very long key over local buffer 1234567890";
    const std::string k2 = "another very long key here 1234567890123";
    m[ssa{k1}] = 1;
    m[ssa{k2}] = 2;
    EXPECT_EQ(m.size(), 2u);
    m.clear();
    EXPECT_EQ(m.size(), 0u);
    m[ssa{k1}] = 3;
    EXPECT_EQ(m[ssa{k1}], 3);
}

TEST(SimStr, CopyCtorAfterHeapShortened) {
    // lstring copy ctor fast path must not read the union local_ field when the source
    // keeps a heap buffer (is_alloced) while size_ is below the short-string threshold.
    lstringa<16> s;
    s.reserve(100);
    s = "ab";
    EXPECT_FALSE(s.is_local());
    lstringa<16> c(s);
    EXPECT_EQ(c, "ab");
    EXPECT_EQ(std::char_traits<char>::length(c.c_str()), 2u);
}

TEST(SimStr, StaticJoinEmptyElements) {
    auto j = [](std::initializer_list<ssa> list, bool tail = false, bool skipEmpty = false) {
        std::vector<ssa> v(list);
        return lstringa<100>::join(v, "/", tail, skipEmpty);
    };
    EXPECT_EQ(j({"", "a"}), "/a");
    EXPECT_EQ(j({"", ""}), "/");
    EXPECT_EQ(j({"a", ""}), "a/");
    EXPECT_EQ(j({"", "a", ""}), "/a/");
    EXPECT_EQ(j({"", "a"}, false, true), "a");
    EXPECT_EQ(j({"", "a"}, true, true), "a/");
}

TEST(SimStr, HashStrMapCopyAssign) {
    hashStrMap<char, int> m1;
    const std::string k1 = "a very long key over local buffer 1234567890";
    const std::string k2 = "another very long key here 1234567890123";
    m1[ssa{k1}] = 1;
    m1[ssa{k2}] = 2;
    {
        hashStrMap<char, int> m2;
        m2[ssa{"temp key inside local? no: a very long temp key 1234567890"}] = 9;
        m2 = m1; // copy-assign over a non-empty map with shared (heap) keys
        EXPECT_EQ(m2.size(), 2u);
        EXPECT_EQ(m2[ssa{k1}], 1);
        EXPECT_EQ(m2[ssa{k2}], 2);
        m2[ssa{k1}] = 5;
    } // m2 destroyed here - m1 shared blocks must stay intact
    EXPECT_EQ(m1[ssa{k1}], 1);
    EXPECT_EQ(m1[ssa{k2}], 2);
}

TEST(SimStr, CStrCStr) {
    cestring<char, 32> ce("hello");
    EXPECT_STREQ(ce.c_str(), "hello");
}

/*!
 * @ru @brief C-строка не должна попадать в ссылочные типы str_src,
 *      в том числе через неявную конвертацию к std::basic_string_view.
 * @en @brief A C-string must not get into str_src reference types,
 *      including through implicit conversion to std::basic_string_view.
 */
TEST(SimStr, NoCStrToRef) {
    static_assert(!std::is_constructible_v<ssa, const char*>, "str_src must not be constructible from const char*");
    static_assert(!std::is_constructible_v<ssa, char*>, "str_src must not be constructible from char*");
    static_assert(!std::is_constructible_v<ssw, const wchar_t*>, "str_src must not be constructible from const wchar_t*");
    static_assert(!std::is_convertible_v<const char*, ssa>);
    // Разрешённые способы остаются доступны / Allowed ways stay available:
    static_assert(std::is_constructible_v<ssa, std::string_view>);
    static_assert(std::is_constructible_v<ssw, std::wstring_view>);
    static_assert(std::is_constructible_v<ssa, const char*, size_t>);
    static_assert(std::is_constructible_v<ssa, const std::string&>);
    // C-строку принимают только *_nt классы / Only *_nt classes accept C-strings:
    static_assert(std::is_constructible_v<stra, const char*>);
}

} // namespace simstr::tests
