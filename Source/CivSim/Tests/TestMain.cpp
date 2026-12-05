#if defined(CIVSIM_HEADLESS_TESTS)
#include "TestHarness.h"

#include <iostream>
#include <stdexcept>

namespace CivSimTest {

namespace {
std::string GDataDir = "Source/CivSim/Data";
}

std::vector<TestCase>& Registry()
{
    static std::vector<TestCase> Tests;
    return Tests;
}

const std::string& DataDir()
{
    return GDataDir;
}

void Fail(const char* File, int Line, const std::string& Message)
{
    throw std::runtime_error(std::string(File) + ":" + std::to_string(Line) + ": " + Message);
}

} // namespace CivSimTest

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        CivSimTest::GDataDir = argv[1];
    }

    int Passed = 0;
    int Failed = 0;
    for (const CivSimTest::TestCase& Test : CivSimTest::Registry())
    {
        try
        {
            Test.Run();
            ++Passed;
            std::cout << "[PASS] " << Test.Name << "\n";
        }
        catch (const std::exception& Error)
        {
            ++Failed;
            std::cout << "[FAIL] " << Test.Name << " -- " << Error.what() << "\n";
        }
    }

    std::cout << Passed << " passed, " << Failed << " failed\n";
    return Failed == 0 ? 0 : 1;
}

#endif // CIVSIM_HEADLESS_TESTS
