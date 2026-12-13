
#include "app/application.h"

int main()
{
    Application app;
    if (!app.init()) return -1;

    while (app.running())
        app.frame();

    return 0;
}