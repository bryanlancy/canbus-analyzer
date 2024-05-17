#include "include/serialmanager.hpp"

#define SERIALIDX_MIN 0
#define SERIALIDX_MAX 10
#define SEARCHTIME_SEC_MAX 10
#define SEARCH_MAX_RETRIES 3

int main(int, char **)
{
    system("clear");

    // Init serial_manager and find target device
    sm::Serial_Manager serial_manager(SERIALIDX_MIN, SERIALIDX_MAX, SEARCHTIME_SEC_MAX, SEARCH_MAX_RETRIES, "CAN init ok!");

    if (serial_manager.has_connection())
    {
        serial_manager.listen_connection();
    }
    else
    {
        std::cout << "Failed to find target device.\n";
    }
}
