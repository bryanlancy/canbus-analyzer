#ifndef SERIAL_MANAGER_H
#define SERIAL_MANAGER_H

#include <iostream>
#include <string>
#include <chrono>
#include <cstring>
#include <ctime>
#include <fcntl.h>   // Contains file controls like O_RDWR
#include <errno.h>   // Error integer and strerror() function
#include <termios.h> // Contains POSIX terminal control definitions
#include <unistd.h>  // write(), read(), close()

namespace sm
{
    class Serial_Manager
    {
    public:
        // Port of current serial connection, -1 if no device
        int serial_port;

        Serial_Manager(int p_min, int p_max, int s_max, std::string tdm);
        void close_connection();
        void listen_connection();

    private:
        // Minimum index when searching for devices, format for device path: "'/dev/ACM' + index".
        int serial_idx_min;
        // Maximum index when searching for devices, format for device path: "'/dev/ACM' + index".
        int serial_idx_max;
        // Maximum amount of time (in seconds) to search for the target device.
        int search_time_max_seconds;
        // Path to device.
        char strSerialPort[0xFF];

        void config_serial(termios &trm);
        void find_target_device_port(std::string target_device_message);
        // TODO Remove function
        void cycle_ports(int &idx);
    };
}

#endif
