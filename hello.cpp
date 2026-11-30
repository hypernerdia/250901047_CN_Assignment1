#include <iostream>

using namespace std;

#ifdef _WIN32
#define PLATFORM "Windows"
#else
#define PLATFORM "Linux"
#endif

int main() {
    cout << "C++ works on " << PLATFORM << "\n";
    return 0;
}
