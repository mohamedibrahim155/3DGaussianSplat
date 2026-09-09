#include "Application.h"

int main()
{
    gs::Application app;

    app.init();
    app.run();
    app.shutdown();

    return 0;
}
