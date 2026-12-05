#pragma once

// Minimal headless test harness. No Unreal dependencies.

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace CivSimTest {

struct TestCase
{
    const char* Name;
    std::function<void()> Run;
};

std::vector<TestCase>& Registry();
const std::string& DataDir();

struct Registrar
{
    Registrar(const char* Name, std::function<void()> Run) { Registry().push_back(TestCase{Name, std::move(Run)}); }
};

// Throws to abort the current test with a message.
[[noreturn]] void Fail(const char* File, int Line, const std::string& Message);

} // namespace CivSimTest

#define CIVSIM_TEST(Name)                                                                    \
    static void Name();                                                                      \
    static CivSimTest::Registrar Name##_Registrar(#Name, &Name);                             \
    static void Name()

#define CHECK(Condition)                                                                     \
    do                                                                                       \
    {                                                                                        \
        if (!(Condition))                                                                    \
        {                                                                                    \
            CivSimTest::Fail(__FILE__, __LINE__, "CHECK(" #Condition ") failed");           \
        }                                                                                    \
    } while (0)

#define CHECK_EQ(Actual, Expected)                                                           \
    do                                                                                       \
    {                                                                                        \
        const auto ActualValue_ = (Actual);                                                  \
        const auto ExpectedValue_ = (Expected);                                              \
        if (!(ActualValue_ == ExpectedValue_))                                               \
        {                                                                                    \
            CivSimTest::Fail(__FILE__, __LINE__, "CHECK_EQ(" #Actual ", " #Expected ") failed"); \
        }                                                                                    \
    } while (0)
