#include "TestMux.h"

int main()
{
    ::testing::InitGoogleTest(&argc, argv);
    int gtest = RUN_ALL_TESTS();
    
    return 0;
}
