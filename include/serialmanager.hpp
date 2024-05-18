#ifndef SERIAL_MANAGER_H
#define SERIAL_MANAGER_H

#include <iostream>
#include <fstream>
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

        Serial_Manager(int p_min, int p_max, int s_max, int r_max, std::string tdm);
        void listen_connection();
        bool has_connection();
        void close_connection();

    private:
        // Minimum index when searching for devices, format for device path: "'/dev/ACM' + index".
        int serial_idx_min;
        // Maximum index when searching for devices, format for device path: "'/dev/ACM' + index".
        int serial_idx_max;
        // Maximum amount of time (in seconds) to search for the target device.
        int search_time_max_seconds;
        // Maximum number of times to retry search for target device.
        int search_max_retries;
        // Number of seconds to sleep to allow for serial connectino to start
        int start_delay;
        // Path to current connection
        std::string current_connection_path;
        // Size of serial read buffer
        int serial_buffer_size;
        // Opening tag char for messages
        char message_start_char;
        // Closing tag char for messages
        char message_end_char;
        // Number of consecutive characters to check for
        int message_tag_char_count;
        // Index representing next buffer read position
        int buffer_read_index;
        // If this message is received, it indicates a request from the device to close the connection
        const char *close_message;
        // Stores previous serial read to handle partial messages that might fall between reads
        char *previous_read_buf;
        // Used to right to logs
        std::ofstream logger;

        // Path to device.
        char strSerialPort[0xFF];

        std::string print_index_position(int index);
        void config_serial(termios &trm);
        void find_target_device_port(std::string target_device_message);
        // TODO Remove function
        void cycle_ports(int &idx);
        int find_tag(char *buffer, int buffer_size, int &i, char target, int target_count);
        int read_serial_buffer(char *serial_buffer);
        int process_message(char *buffer, int start_index, int end_index);
    };
}

#endif
