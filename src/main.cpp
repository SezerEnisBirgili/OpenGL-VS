
#include "app/application.h"

int main()
{
    try {
        Application app;

        if (!app.init()) 
            return -1;
        while (app.running()) 
            app.frame();
    }
    catch (const std::exception& e) 
    {
        Log::error("Fatal", "Unhandled exception: {}", e.what());
        return -1;
    }

    return 0;
}