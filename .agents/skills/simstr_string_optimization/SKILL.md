---
name: simstr_string_optimization
description: Optimizing work with string data using simstr objects
---
# Skills: optimizing string handling with simstr

A practical reference (playbook) of typical techniques extracted from actual edits
made in the working directory. The goal is to write string code with simstr (`ssa`, `stringa`, `stra`)
expressively, without extra copies and without repeated substring searches.

Related documents:
- `include/simstr/strexpr.h` - documented source code
- `include/simstr/sstring.h` - documented source code
---

## 1. String types: which one to use when

| Type | What it is | When to use |
|------|------------|-------------|
| `ssa` (`simple_str<u8s>`; the library alias for a slice result is `str_piece`) | **non-owning** view (pointer+length), like `string_view`; returned by `slice/prefix/tail/suffix/operator[]` | read-only parameters, intermediate slices, search arguments |
| `stringa` (`sstring<u8s>`) | owning string (SSO/heap) | **long-lived storage**: global variables, class members, values returned from functions (including assigning the result into class members) |
| `stra` (`simple_str_nt<u8s>`) | **view** on a **null-terminated** string (pointer+length) | immutable argument passed into the C-API (there — `.c_str()`); sources — string literals, owning strings, ctor from a C string |
| `lstringa<N>` | owning string with an **internal buffer** of `N` | **one-shot actions** in a local scope: build and use immediately (a buffer for a message, parsing); several modifications before use; buffer ≈ maximum result size |

Rules:
- A read-only parameter — pass `ssa`, not `const stringa&` (no extra copying),
  **but only if the parameter is not passed further into the C-API**. If a null-terminated
  string is required by a third-party API — make the parameter `stra`.
- A slice `slice/prefix/tail/suffix` returns `ssa` (view, library alias `str_piece` = `simple_str`). All **owning** strings
  (`stringa`, `lstringa<N>`) are constructed from `ssa`; make a slice into an owning object via
  `slice_to` with `auto`: `auto str = text.slice_to<stringa>(...)`. A slice **must not** be stored in `stra` —
  `stra` does not own, there is nowhere to keep the slice data.
- Slice optimization `stringa → stringa`: if the slice equals the whole string, `slice_to<stringa>`
  returns a copy of the original `stringa` with a **shared immutable buffer** (reference count increment),
  instead of copying all characters (`res.is_same(*this)` → `T{*this}`; the `sstring` copy-ctor for `Shared`
  calls `SharedStringData::incr()`, no `memcpy` of characters).
- **Owning** strings are only `stringa` (`sstring`, SSO + shared immutable buffer) and
  `lstringa<N>` (local buffer). They store the data and can serve as the source for a view.
- `stra` (`simple_str_nt`) — **non-owning**: it is a view that asserts null-termination so that a
  string can be passed into the C-API without copying into a temporary buffer. Sources: string literals
  (static storage), owning strings (which must outlive the view), the explicit constructor from a C string
  `stra{const char*}` (the only one that calls `strlen`). The view's lifetime is tied to its source.
- Access to a C string (`const char*`) — **only the explicit `c_str()` method**. It exists for **null-terminated**
  types — `stringa`/`sstring`, `lstringa<N>`/`lstring` and `stra`/`simple_str_nt` (defined in the
  `null_terminated` mixin, strexpr.h:3106; for owning types it is available through `str_storable` + `null_terminated`).
  **There is no implicit conversion operator to `const K*` in the library** (removed in 2.2.0): wherever
  `const char*` is needed (C-API functions, third-party headers, variadic calls), write `.c_str()` **explicitly**.
  The **plain view `ssa`/`simple_str`** has neither `c_str()` nor null-termination (it does not promise a trailing
  null) — use `stra` for the C-API.
  ⚠️ Reason for explicitness: the implicit `operator const K*` conflicted with `operator std::basic_string`
  (strexpr.h:3451) — the assignment `std::string s = stra;` became **ambiguous**. After the operator was removed,
  such assignments/copies into `std::string` work normally.
  For other target types state the conversion explicitly: `std::string` — `.to_string()` or `std::string{...}`;
  `std::string_view` — `.to_sv()` (strexpr.h:3421); `std::filesystem::path` — `std::filesystem::path{ s.to_sv() }`.
- **`stringa` vs `lstringa<N>`** — choose by **lifetime**, not by the number of expressions:
  - **Long-lived storage** — global variables, class members, accumulating into a vector without further modification,
    returning from a function when the result is going to be assigned into a class member: use `stringa` (heap/SSO + shared
    immutable buffer, cheap copy/move, size not limited by a local `N`,
    stringa: 24 bytes → SSO 23 characters, lstringa<>: 32 bytes → SSO 15 characters).
  - **One-shot/local** action — build and use immediately (a buffer for a message,
    parsing, several `result += ...` in one scope), calling a function with a composite string: use `lstringa<N>` with
    an internal buffer sized roughly for the maximum result size (for example `max_string_length`, `<256>`) — no
    extra heap spending on intermediate strings, but the string lives only in the local scope.
  - A function builds and returns text — build it in lstringa, return stringa via std::move.
    But if the call comes from a catch block — return lstringa with a large buffer, there may be no memory left for an allocation.
    Building into one buffer by several functions — pass each of them a reference to the lstringa as a parameter.
- For pure transformation/parsing without accumulation, keep an `ssa` view chain.

```cpp
// Long-lived storage / returned into a class member → owning stringa
stringa msg = "Header mismatch: expected [" + expected + "], got [" + actual + "]";

// Local, several modifications in one scope → lstringa<N> sized for the maximum
lstringa<Decimal34::max_string_length> result = e_if(negative, "-") +
    coefficient.prefix(1) + "." + coefficient.tail(1) +
    "E" + e_if(adjusted_exponent > 0, "+") + adjusted_exponent;

// A one-shot message built by a single expression, passed to an API with an ssa parameter —
// into a buffer of the required size, without heap
sync_out(lstringa<256>{"!<"_ss + tr_id + "> want sleep " + sleep_time + " seconds\n"});

// Parsing without accumulation — a view chain with no buffer
auto query = _query.trimmed_left().trimmed_right_with_spaces(";");
if (auto rest = query.strip_prefix_ia("sleep")) { auto [v, ec, _] = rest->to_int<size_t>(); ... }
```

---

## 2. Deprecated API → new one (migration)

| Was (deprecated) | Now |
|------------------|-----|
| `s.substr(start, len)` | `s.substring(start, len)` (index-based) or `s.slice_to<T>(start, end)` |
| `s.mid(pos)` / `s.mid(0, n)` | `s.slice(pos, to_end)` / `s.prefix(n)` / `s.substring(pos, to_end)` |
| `s(from, len)` (operator()) | `s.slice(from, len)` / `s.slice(from_end(k), len)` |
| `s(-3)` (slice from the end) | `s.suffix(3)` / `s.slice(from_end(3), to_end)` |
| `for_all_finded(...)` | `for_all_founded(op, needle)` |
| `s.split<std::vector<ssa>>(delim)` (container materialization) | `for (auto sp = s.splitter(delim); !sp.is_done();) { auto piece = sp.next(); ... }` |

`substr` is marked `[[deprecated("Use substring(start, end)")]]` — do not use it.

---

## 3. Slices: `prefix` / `tail` / `suffix` / `slice` + search boundaries

Methods (all accept `size_t` **or** a search operator):
- `prefix(n)`   = `slice(0, n)`            — the first `n` characters (up to the separator).
- `tail(n)`    = `slice(n, to_end)`       — everything starting at position `n`.
- `suffix(n)`  = `slice(from_end(n), to_end)` — the last `n` characters.
- `slice(start, end)` / `operator[](start, end)` — an arbitrary range; the result is `ssa` (view).
- `slice_to<T>(start, end)` — the same slice, but with an owning result of type `T` (for example `stringa`).

Always try to replace a two-argument `slice` with the more expressive `prefix`/`tail`/`suffix`:
- The first boundary is `0` → `prefix(...)`: `slice(0, n)` → `prefix(n)`,
  `slice(0, "x"_boe)` → `prefix("x"_boe)` ("the first N" / "everything up to the separator").
- The second boundary is `to_end` → `tail(...)`: `slice(n, to_end)` → `tail(n)`,
  `slice(":"_eoa, to_end)` → `tail(":"_eoa)` ("everything after the separator", without an explicit `to_end`).
- Counting from the end → `suffix(...)`: `slice(from_end(n), to_end)` → `suffix(n)`
  ("the last N", no need to compute the string length).
- The owning variant of the same operations is `slice_to<T>`, but `prefix`/`tail`/`suffix` return
  `ssa` (view); if the result must own the data — write `slice_to<T>(...)` explicitly.
- If there is no skip or offset — replace search boundaries with the literals ""_boa, ""_eoa and similar.
- Keep the raw `slice(start, end)` only when **both** boundaries are arbitrary (neither "from the start",
  nor "to the end", nor "from the end") — otherwise the named method reads better.

```cpp
// Refactoring the code base: "everything after \":\"" — tail reads better than slice with to_end
const_input.slice(":"_eoa, to_end)   →   const_input.tail(":"_eoa)
tbl_name.slice(0, "."_boe)                →   tbl_name.prefix("."_boe)
str.slice(from_end(4), to_end)          →   str.suffix(4)
```

Search boundaries (they specify a position via a substring search):

| Literal | Functional form | Found | Not found |
|---------|-----------------|-------|-----------|
| `"x"_boa`   | `begin_or_all{"x"}`   | position of the start of the match | the whole string (→ start) |
| `"x"_eoa`   | `end_or_all{"x"}`     | position after the match          | the whole string (→ end) |
| `"x"_boe`   | `begin_or_empty{"x"}` | position of the start of the match | empty string (→ 0) |
| `"x"_eoe`   | `end_or_empty{"x"}`   | position after the match          | empty string (→ 0) |
| `"x"_bloa` / `"x"_eloa` | `begin_last_or_all{"x"}` / `end_last_or_all{"x"}` | the same, but the **last** occurrence | the whole string |
| `"x"_bloe` / `"x"_eloe` | `begin_last_or_empty{"x"}` / `end_last_or_empty{"x"}` | the same, but the **last** occurrence | empty string |

The literal is a suffix applied to the **needle string**: `":"_eoa`, `"."_boe`, `"\n"_eoe` (not the text
`"_eoa"` inside the quotes). The functional form specifies the search parameters:

```cpp
begin_or_all{"needle", offset, skip}   // offset — the position to start searching from; skip — how many occurrences to skip
```

**`offset`** and **`skip`** are **optional** parameters (default `0`). The literal form `"x"_eoa`
is always equivalent to `offset = skip = 0`; to skip occurrences (for example the second one:
`begin_or_all{"abc", 0, 1}`) or to search from a shifted position, the functional form is required.

Examples from the code base:
```cpp
m_input = const_input.slice(":"_eoa, to_end);          // everything after the ":" prefix
auto file = uinput.m_input.slice("from"_eoa, to_end).trimmed();
stringa scheme = tbl_name.prefix("."_boe);                  // "schema.name" → the schema before "."
stringa name   = tbl_name.tail("."_eoa);                    //                  the name after "."
str = str.tail("\n"_eoe);                                    // drop the first line
```

---

## 4. Splitting a string in ONE PASS

Searching for a separator and then taking the slices before and after it, or two `substring`/`slice`
calls with search boundaries for the same separator — i.e. **searching for the substring twice** —
should be replaced with `before_and_after(separator)`.

```cpp
// Was: two searches for ' ' (begin_or_empty + end_or_all)
version = githash_str.substring(0, begin_or_empty{' '});
timestamp = githash_str.substring(end_or_all{' '}, to_end);

// Or this pattern
const size_t sep = githash_str.find(' ');
version = githash_str.prefix(sep);
timestamp = githash_str.tail(sep + 1);
// Now: a single before_and_after
auto [version, timestamp, pos] = githash_str.before_and_after(" "_boe);
```

Choosing the approach:
- You need the index itself / there is a "found / not found" branch / special handling of the end → **one `find`** +
  `prefix/tail` + a `str::npos` check.
- Simply "everything up to the separator" and "everything after it" without branching → search boundaries
  (`prefix("."_boe)`/`tail("."_eoa)`) — readable and sufficient.

`find(ch)` returns the index of the first occurrence or `str::npos` (`simstr::str::npos` = `size_t(-1)`).
`find_or_all(ch)` returns the string length instead of `npos`.

---

## 5. Iterating over lines with `splitter` (without a materialized container)

```cpp
// Was: split<std::vector<ssa>>() — builds a vector of strings
for (auto line_range: sv.split<std::vector<ssa>>("\n")) { ... }

// Now: a lazy splitter, piece by piece
for (auto sp = sv.splitter("\n"); !sp.is_done();) {
    auto line = sp.next();               // ssa (view), no copies
    if (!line.is_empty()) { ... }
}
```
Manual `find('|')/substr` loops are likewise replaced with `splitter`.

---

## 6. String expressions: concatenation and message formatting

A string literal on its own is **not** a string expression. While the `+` chain does not yet contain **any** string
operand (`stringa`/`ssa`/`stra`/`lstringa`/the result of `_ss`), the leftmost `+` is interpreted as plain C —
pointer arithmetic (`const char*` + `number`) or concatenation of `literal + literal`. Such a literal must be
turned into an expression with the **`_ss`** suffix (or with the anchor `eea`/`e_t`).
Adding to a constant pointer produces a string containing its address in hex format.
```cpp
// Will NOT compile: const char* + std::string
diff = "Row count mismatch: expected " + std::to_string(n);

// A number and a literal on the left edge = pointer arithmetic → the ADDRESS gets inserted, not the text:
lstringa<512> a = id + "/";             // does not convert to lstringa
// The next line compiles, but instead of `id + "/"` an address gets inserted!
// The compiler treats `id + "/"` as "a constant pointer to the literal "/", shifted by id",
// i.e. const char* + number → pointer arithmetic
// and then the operator adding a constant pointer and a string object kicks in
lstringa<512> b = id + "/" + name;
lstringa<512> c = "count: " + count;    // const char* + number → pointer arithmetic

// OK: an anchor on the left edge makes the literal a string expression
diff_message = "Row count mismatch: expected "_ss + expected.size() + ", got " + actual.size();
lstringa<512> e = id + "/"_ss + name;   // number + SimStr
lstringa<512> f = "count: "_ss + count; // consteval simple_str_nt + number
```

The `_ss` rule — exactly **one** anchor at the "left edge" of the chain:
- **REQUIRED** if the literal lands on the very first `+`, where there is no string operand yet, namely when it:
  1) stands **right after the number that opens the expression**: `f = num + "text"_ss`;
  2) stands **first, with a number right after it**: `f = "text"_ss + num`.
  Otherwise `const char*` + `number` = pointer arithmetic: either `lstringa` will not build, or (if
  `+ SimStr` follows, e.g. `num + "a" + name`) the **address** of the literal is silently inserted instead of the text.
- **NOT REQUIRED** as soon as there is already a string operand/expression on the left:
  - `literal + SimStr`: `"<no thread?>" + name()`; `SimStr + literal`: `name + "B"`;
  - a literal after a number but with a string already on the left: `name + num + "text"`, `num + name + "text"`.
- Further along the chain each literal relies on an already-built string expression and concatenates correctly.

- `+` concatenates expressions/literals/numbers; the result is assigned into an **owning** `stringa` or lstringa
  (an expression cannot be assigned into a `stra` view — there is nowhere to keep the result buffer).
  Do not assign into auto variables — that does not materialize the expression into text, it keeps dangling references to temporary objects.
- Remove `std::string` + `std::to_string(...)`: keep messages in `stringa`.
- Expression helpers:
  - `e_join<AfterLast=false, SkipEmpty=false>(container, "|")` — concatenation.
  - `e_choice(cond, A, B)` — if `cond` then `A`, otherwise `B` (choosing one of two branches).
  - `e_if(cond, "x")` — a string or empty depending on the condition; a special case of `e_choice(cond, "x", empty)`.
  - `e_repl(src, "from", "to")` — replacing occurrences.
  `e_choice`/`e_if` have overloads taking **plain literals** as branches (`e_choice(cond, text, "empty")`,
  `e_choice(cond, "false", "true")`), while an expression branch may need `_ss`/`eea`/`e_t(...)`.

Examples from the code base:
```cpp
item.expression = e_repl(text.trimmed_with_spaces("\n"), "\n", " ");
return {false, "Header mismatch: expected [" + expected + "], got [" + actual + "]"};
result += "E" + e_if(adjusted_exponent > 0, "+") + adjusted_exponent;
return e_join(parts, "|");
store += e_choice(col == placement.count_ - 1, "\n", "|");                 // separator: newline after the last column, otherwise "|"
columns.push_back(e_choice(name.is_empty(), "?column?", name));           // fallback column name if it is empty
response_ += "Z\0\0\0\x5" + e_choice(session_->tx_has_error(), "E", "T");   // transaction status in the binary protocol
std::cout << lstringa<128>{"Describe " + e_choice(type == 'S', "prepared statement", "portal") + " \"" + name + "\""} << std::endl;
```

---

## 7. Trimming and comparison — simstr methods instead of manual arithmetic

- `is_empty()` instead of `.empty()` / `== ""`.
- `trimmed()` / `trimmed_left(chs)` / `trimmed_right(chs)` / `trimmed_with_spaces(chs)` — trimming.
  Replace a manual check of the trailing `'\n'` (`if (last=='\n') --len;`) with `.trimmed_right("\n")`.
- `starts_with` / `ends_with`; case-insensitive ones: `equal_ia`, `starts_with_ia`/`_iu`, `compare_ia`/`_iu`.
- Wrap an environment variable straight into a string: `stra{std::getenv(...)}` and compare with
  `== "0"` / `equal_ia("false")` instead of using `std::atoi`/manual parsing of `char*`.

---

## 8. Substring and character search methods

### 8.1. `find` — position of the first occurrence

| Overload | What it searches for | Return |
|----------|----------------------|--------|
| `find(K s, size_t offset = 0)` | a single character | index of the first occurrence from `offset`, or `str::npos` |
| `find(str_piece pattern, size_t offset = 0)` | a substring | index of the start of the match, or `str::npos` |
| `find(const K* pattern, size_t lenPattern, size_t offset)` | a substring (raw pointer + length) | index of the start of the match, or `str::npos` |

`str::npos` = `size_t(-1)`. Always compare with `simstr::str::npos`, not with `-1` or `0`.

```cpp
size_t pos = s.find(' ');             // the first space
size_t pos = s.find("sep", 5);        // substring "sep", starting from index 5
if (pos == simstr::str::npos) { ... } // not found
```

### 8.2. `find_end` — the position **after** the match

Returns the index immediately after the found substring, which is convenient for "cut off the tail after a separator":

```cpp
size_t after = s.find_end("delim");   // == s.find("delim") + len("delim"), or npos
```

Equivalent in behaviour to `end_or_all{"delim"}` (§3), but it returns a plain index for explicit logic.

### 8.3. `find_or_all` — without branching on `npos`

Instead of `npos` it returns **the length of the string** (so the slice `slice(pos, to_end)` yields an empty tail).
Convenient when the absence of a separator means "the whole remainder":

```cpp
size_t sep = line.find_or_all(' ');   // if there is no space — returns line.length()
ssa cmd = line.prefix(sep);           // the whole string if there is no separator
```

### 8.4. `find_last` — the last occurrence (searching from the end)

| Overload | Return |
|----------|--------|
| `find_last(K s, size_t offset = -1)` | index of the **last** occurrence of character `s`, or `npos`. `offset` is the upper search bound (by default the whole string) |
| `find_last(str_piece pattern, size_t offset = -1)` | index of the start of the **last** occurrence of the substring, or `npos` |

```cpp
size_t dot = path.find_last('/');     // position of the last '/' (file name)
size_t nl  = text.find_last('\n', pos); // the last '\n' before position pos
```

Equivalent to the `"_bloa"` / `"_eloa"` boundaries (§3), but it returns an index for explicit logic.

### 8.5. `find_all` / `find_all_to` — all occurrences

```cpp
std::vector<size_t> positions = s.find_all("needle");         // all positions of the substring
auto limited = s.find_all("ab", 3, 2);                        // from offset=3, at most 2 occurrences
```

- `find_all(str_piece pattern, size_t offset = 0, size_t maxCount = 0)` → `std::vector<size_t>`
  (`maxCount = 0` — unlimited).
- `find_all_to(To& to, str_piece pattern, size_t offset = 0, size_t maxCount = 0)` — appends the positions
  into an existing container `To` without creating a new one.

### 8.6. `for_all_founded` — a callback for each occurrence (without allocating a vector)

```cpp
size_t count = 0;
s.for_all_founded([&](size_t pos) { count++; }, "needle");
```

Template method `for_all_founded(const Op& op, str_piece pattern, size_t offset = 0, size_t maxCount = 0)`.
It calls `op(size_t position)` for every match. It avoids creating a `std::vector` when the position is needed
only "in the moment" (counting, modifying an external structure). Equivalent of the old name `for_all_finded`.

### 8.7. Presence predicates

| Method | Semantics |
|--------|-----------|
| `starts_with(str_piece prefix)` | the string **starts with** `prefix` |
| `starts_with_ia(str_piece prefix)` | the same, ASCII case-insensitive |
| `starts_with_iu(str_piece prefix)` | the same, Unicode case-insensitive (up to BMP) |
| `ends_with(str_piece suffix)` | the string **ends with** `suffix` |
| `ends_with_ia(str_piece suffix)` | the same, ASCII case-insensitive |
| `ends_with_iu(str_piece suffix)` | the same, Unicode case-insensitive |
| `prefix_in(str_piece text)` | **the current string** is a prefix of `text` (the reverse check) |

**Rule:** by default use the case-sensitive methods (`find`, `starts_with`,
`ends_with`) — they are faster and give an exact match. Use the case-insensitive variants
(`starts_with_ia`/`_iu`, `ends_with_ia`/`_iu`, `equal_ia`/`_iu`, `compare_ia`/`_iu`)
**only with explicit indications** that case-insensitivity is required: the input text
may have arbitrary case and the semantics demand a match regardless of it
(SQL keywords, type names, setting values, user input, file paths on Windows).

```cpp
// Exact match — the preferred variant (faster, no per-character normalization)
if (filename.ends_with(".json")) { ... }
if (line.find("//") != str::npos) { ... }

// Case-insensitivity — only when explicitly required
if (query.starts_with_ia("SELECT")) { ... }   // SQL keywords: arbitrary case
if (encoding.equal_ia("utf8")) { ... }        // settings: "UTF8" == "utf8"

// Platform-driven choice — OS semantics dictate case-insensitivity
// The Windows file system is case-insensitive for names, so _ia is needed there:
#ifdef _WIN32
    if (fileName.ends_with_ia(suffix)) { ... }   // "File.TXT" == "file.txt"
#else
    if (fileName.ends_with(suffix)) { ... }      // "File.TXT" != "file.txt"
#endif
```

### 8.8. Searching in `hashStrMap` — a hash dictionary with string keys

For "string → value" dictionaries (`hashStrMapA`, `hashStrMapAIA`, `hashStrMapAIU`):

| Method | Return | When |
|--------|--------|------|
| `map.find(key)` | `iterator` (`end()` if absent) | classic iterator search |
| `map.existed(key)` | `std::optional<const T&>` | `if (auto v = map.existed(k)) { use(*v); }` |

The `key` is passed as `ssa`/a `_h` literal (or `_ia`/`_iu` for case-insensitive maps).
The key hash is computed at compile time for `_h`/`_ia`/`_iu` literals.

```cpp
static inline const hashStrMapA<type_id> map_type_sql = { {"bool"_h, type_id::BOOLEAN}, ... };
if (auto fnd = map_type_sql.existed("int4"_h)) {
    type_id tid = *fnd;
}
```

### 8.9. Choosing a method: cheat sheet

| Task | Method |
|------|--------|
| Does the substring exist (bool) | `find(...) != str::npos` or `contains(....)` |
| Position of the first occurrence | `find(pattern)` / `find(pattern, offset)` |
| Position **after** the first occurrence | `find_end(pattern)` |
| Position of the **last** occurrence | `find_last(pattern)` |
| Slice "before the separator" + "after the separator" without a branch | `prefix("x"_boe)` / `tail("x"_eoa)` (§3) |
| The same, but the index is needed / there is a "not found" branch | one `find` + `prefix`/`tail` (§4) |
| All positions | `find_all(pattern)` → vector |
| Walk all occurrences without allocation | `for_all_founded(op, pattern)` |
| The string starts/ends with something | `starts_with` / `ends_with` — exact match by default |
| Case-insensitivity explicitly required | `starts_with_ia`/`_iu` / `ends_with_ia`/`_iu` / `equal_ia`/`_iu` |
| Does the dictionary contain a key | `hashStrMap.existed(key)` → optional |
| Splitting into parts | `splitter(delim)` (§5) or `split<T>(delim)` |

---

## 9. Common pitfalls

- **`number + literal` / `literal + number` on the left edge** without `_ss` is pointer arithmetic: either
  `lstringa` will not build, or (with a further `+ SimStr`, e.g. `num + "a" + name`) the **address** of the
  literal is silently inserted instead of the text. Put `_ss` on the literal of the very first `+`; as soon as
  there is already a string operand on the left (`name + num + "text"`, `"<no thread?>" + name()`) — the anchor is not needed (see §6).
- **`"x"_boe` and `"x"_eoa` are not symmetric**: `prefix("x"_boe)` yields empty when the needle is not found, while `tail("x"_eoa)` yields
  the whole string. For "schema/name" this is meaningful; for "split exactly at the first separator" — check the
  semantics against a `find`-based branch.
- **`find` returns `str::npos`** (`size_t(-1)`), not a `-1` int — compare with `simstr::str::npos`,
  not with `0`. Do not compute `sep + 1` without checking `npos` (overflow).
- `slice/prefix/tail/suffix` → `ssa` (view). Do not store a view into a non-owning type — a slice cannot be stored in `stra`.
- `substr` is deprecated — caught by `-Wdeprecated`; use `substring`/`slice`.

---

## 10. How to verify edits

A full build of individual test targets may not be configured in the current build directory
(`_build/objs/<preset>`). The minimal syntax check of a pattern is a targeted `-fsyntax-only` run against the simstr headers:

```bash
g++ -std=c++20 -fsyntax-only -I include check.cpp
```
where `check.cpp` includes `simstr/sstring.h`, does `using namespace simstr;` and reproduces
the pattern being checked (`find` + `prefix/tail` into `std::tuple<stringa,stringa>`). For a full check,
build the corresponding test target in a configured environment.

## 11. Idioms of the simstr string library

Mechanics of string literals (simstr, sstring.h):
- **`"..."_ss`** — `consteval` → `simple_str_nt<u8s>` (that is, `stra`): a view on a literal with an already
  computed length. That is exactly why, with `_ss`, a literal becomes a string expression and concatenates
  with numbers (see §6), and it can be passed into the C-API as a null-terminated string — via `.c_str()`.
- **`"..."_h` / `_ia` / `_iu`** — `consteval HashKey` (case-sensitive / ASCII / Unicode
  case-insensitive): a string key with a **hash computed at compile time**.

### 11.1. Static strings — `constexpr auto X = "..."_ss;`
Zero cost (a pointer to the literal + a precomputed length), no runtime initialization:
```cpp
constexpr auto DESCRIPTION_SPECIAL_NAN = "NaN"_ss;
constexpr auto ERROR_MESSAGE_INVALID_SYNTAX = "invalid input syntax for type {}"_ss;
```

### 11.2. String keys — `hashStrMap` + the `_h` literal, not `std::unordered_map<string, …>`
`hashStrMapA/IA/IU` (keys with a compile-time hash) and access via `e["field"_h]` — no runtime hashing
and no per-key string storage. Lookup: `.find(key)` / `.existed(key)`; `_ia`/`_iu` — case-insensitive.
```cpp
static inline const hashStrMapA<type_id> map_type_sql = { {"bool"_h, type_id::BOOLEAN}, ... };
auto res = e["result"_h];                       // access to a JSON field by hash key
if (auto fnd = map.existed(name)) { ... }       // instead of std::unordered_map::find + end()
```
Practice: for "string → value" dictionaries and JSON/key parsing use `hashStrMapA` and `_h`,
instead of `std::unordered_map<stringa/stringa, …>` and copies of `map_type_id_sql`.

### 11.3. Parsing numbers — `to_int<…>()` → `convert_result`, not `atoi/stoi`
```cpp
struct convert_result<T> { T value; IntConvertResult ec; size_t read; };
auto [val, ec, read] = s.to_int<size_t>();                 // template parameters: Base/Overflow/WS/Sign
if (ec == IntConvertResult::Success) { ... }
auto [v2, e2, _] = rest->tail(read).to_int<size_t>();      // continue parsing from tail(read)
```
Use `to_int` together with `strip_prefix_ia(...)`/`tail(read)`/search boundaries — a single safe
parser without `std::stoi/atoi` and without manual indexes (see §4-5).

### 11.4. Initializing a string with a writer functor (`to_str_expr`) — an analogue of `resize_and_overwrite` with a retry
`to_str_expr()`/`place(p, max_len)` is **initializing a string object with a writer functor**:
the functor `[this](char* p, auto max_len) -> size_t` writes characters into the caller's buffer and returns
the length written. For `std::basic_string` this maps directly onto `resize_and_overwrite(l, fill)`
(strexpr.h: before C++23 — `resize` + `data()`).
**Unlike `resize_and_overwrite`**, which is called once, this protocol allows
**several functor invocations if the buffer turns out to be too small**: the string grows and repeats the call until
everything fits. It is used mainly for **calling a C-API that requires a buffer and a size**:
```cpp
// The PGTYPES C-API writes into buffer p and returns the length (or the required length if the buffer is too small)
lstringa<sql_timestamp::max_string_length> sql_timestamp::to_str_expr() const {
    return [this](auto p, auto) { return try_PGTYPEStimestamp_to_asc(m_microseconds, p); };
}
lstringa<sql_timeinterval::max_string_length> sql_timeinterval::to_str_expr() const {
    return interval_out(*this);              // inside: try_PGTYPESinterval_to_asc(&i, p)
}
```
Practice: when a C function requires `(char* buffer, size_t size)` — do not allocate your own buffer
manually, use a writer functor instead; the string object allocates/grows the buffer itself and
repeats the call when there is not enough space. For a fixed maximum result size (known
in advance) — `lstringa<max_string_length>`; when the size is unknown in advance — a dynamic `stringa` with
a retry. To pass the result further into the C-API — `to_nts().c_str()` (see §1/§3).

---

## 12. UTF conversion between character types

The library treats code units as follows: `char` → UTF-8, `char16_t` → UTF-16, `char32_t` → UTF-32,
`wchar_t` → UTF-16 (Windows) / UTF-32 (Linux). Representations: `ssa`/`stra` (UTF-8), `ssu`/`stru`
(UTF-16), `ssuu`/`struu` (UTF-32), `ssw`/`strw` (wchar); the owning `stringa`/`lstringa<N>` — UTF-8.
Owning strings inherit `from_utf_convertible`, so a conversion **changes the length** (UTF is multibyte):
the buffer size is computed via `utf_convert_selector<From,To>::need_len` (`lstringa<N>` needs headroom).

Two ways to convert (the condition in both is `From != To`, same-named types are not converted):

**1. Initializing an object of one character type with an object of another** — automatic transcoding:
```cpp
ssu u16view = ...;                          // UTF-16 view
stringa u8 = u16view;                       // UTF-16 → UTF-8 (stringa = sstring<u8s>)
std::basic_string<char16_t> u16{ssa_text};  // UTF-8 → UTF-16
```
The constructors of `stringa`/`lstringa<N>` (`sstring`/`lstring`) accept `simple_str<O>` (`O != K`) and
perform `init_from_utf_convertible`.

**2. The `e_utf<To>(from)` converter inside string expressions** — `From` is deduced from the argument:
```cpp
fast_temp_buffer_u8 = e_utf<u8s>(t.to_ssu());     // UTF-16 → UTF-8 into stringa
fast_temp_buffer_u8 = e_utf<u8s>(to_ssu());       // a class member returning a UTF-16 view
result = e_utf<u16s>(ssa_text) + suffix;          // UTF-8 → UTF-16 inside a concatenation chain
```

Practice: for a one-off character-type conversion — **initialize an object of the other type** (short,
no explicit converter); for a conversion inside a concatenation chain or into a receiving buffer —
**`e_utf<To>(...)`** as part of the expression.

## 13. Stream output and formatting
Do not use `printf`, `fprintf` and similar methods for printing messages — use `std::cout`, `std::err`.
When printing constructed messages, prepare them in a local buffer where possible and print them in one go.
If no special formatting is needed, use string expressions to build the local buffer.
Simple number formatting inside string expressions is done with `e_int<>`, `e_hex<>` or via `operator/`
with the formatters `0xXXXXX_fmt` or `NNN_f16`.
For more complex formatting use the `format`, `vformat` methods, identical to `std::format` and `std::vformat`.
Examples:
```cpp
// Was
printf("Loops count %i, time %ims\n", count, time);
// Now
std::cout << lstringa<60>{"Loops count "_ss + count + ", time " + time + "ms\n"};
// Was
printf("Value is 0x%08X\n", value);
// Now
std::cout << lstringa<60>{"Value is " + value / 0x16aE08_fmt + "\n"};
// Was
std::cout << std::format("{2}{1}", 1, 2);
// Now
std::cout << lstringa<60>{}.format("{2}{1}", 1, 2);
```
