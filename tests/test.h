#pragma once
#include <cstdio>
#include <functional>
#include <vector>
struct Test { const char* name; std::function<void()> run; };
std::vector<Test>& tests();
extern int failures;
struct Reg { Reg(const char* n, std::function<void()> f) { tests().push_back({n, f}); } };
#define TEST(n) static void n(); static Reg reg_##n(#n, n); static void n()
#define CHECK(x) do { if (!(x)) { ++failures; std::printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } } while (0)
#define EQ(a, b) do { auto a_ = (a); auto b_ = (b); if (!(a_ == b_)) { ++failures; \
    std::printf("  FAIL %s:%d %s: %s != %s\n", __FILE__, __LINE__, #a, show(a_).c_str(), show(b_).c_str()); } } while (0)
#include <string>
inline std::string show(const std::string& s) { return s; }
inline std::string show(const char* s) { return s; }
template <class T> std::string show(T v) { return std::to_string(v); }
