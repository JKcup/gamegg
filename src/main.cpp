
#include "core/application.h"
#include "resource/resource_test.h"

int main(int argc, char* argv[]) {
    if (!RunResourceSystemTests()) {
        return 1;
    }

    Application application;

    if (!application.Initialize(argc, argv)) {
        return 1;
    }

    application.Run();
    application.Shutdown();

    return 0;
}
