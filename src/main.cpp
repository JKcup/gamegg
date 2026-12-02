
#include "core/application.h"

int main(int argc, char* argv[]) {
    Application application;

    if (!application.Initialize(argc, argv)) {
        return 1;
    }

    application.Run();
    application.Shutdown();

    return 0;
}
