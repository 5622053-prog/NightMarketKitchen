#include "Gameplay/Stage6SelfCheck.h"

#include <iostream>

int main()
{
    const bool ok = nmk::RunStage6SelfCheck();
    std::cout << "selftest_stage6: " << (ok ? "OK" : "FAILED") << "\n";
    return ok ? 0 : 1;
}
