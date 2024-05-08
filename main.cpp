#include "include/serialmanager.hpp"

#define SERIALIDX_MIN 0
#define SERIALIDX_MAX 5
#define SEARCHTIME_SEC_MAX 5

int main(int, char **)
{
    // Init serial_manager and find target device
    sm::Serial_Manager serial_manager(SERIALIDX_MIN, SERIALIDX_MAX, SEARCHTIME_SEC_MAX, "CAN init ok!");
    serial_manager.listen_connection();
}
