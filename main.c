#include "consoleIo.h"
#include "services.h"

int main(void)
{
    const int code = runConsole();
    servicesShutdown();
    return code;
}
