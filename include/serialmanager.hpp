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
#include <functional>

#include "canmessage.hpp"

namespace sm
{
    class Serial_Manager
    {
    public:
        // If auto_find is false, constructor does not search for device or open logger (for GUI use).
        Serial_Manager(int p_min, int p_max, int s_max, int r_max, int b_max, std::string tdm, bool auto_find = true);

        // Port of current serial connection, -1 if no device
        int serial_port;

        void listen_connection();
        bool has_connection();
        void close_connection();
        // If cancel_check is provided and returns true, search stops and no device is opened.
void find_target_device_port(std::string target_device_message, std::function<bool()> cancel_check = nullptr);
        std::string get_connection_path() const { return current_connection_path; }

        // When set, parsed CAN messages are reported via callback instead of message_group_/cout (for GUI worker thread).
        using can_message_callback_t = std::function<void(const can::CanMessage&)>;
        void set_can_message_callback(can_message_callback_t cb) { can_message_callback_ = std::move(cb); }

    private:
        // Path to device.
        char str_serial_port[0xFF];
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
        // Groups CAN messages by ID (used in CLI mode when no callback set)
        can::MessageGroup message_group_;
        // When set, parsed CAN messages are reported here (GUI mode)
        can_message_callback_t can_message_callback_;

        std::string print_index_position(int index);
        void config_serial(termios &trm);
        void cycle_ports(int &idx);
        int find_tag(char *buffer, int buffer_size, int &i, char target, int target_count);
        int read_serial_buffer(char *serial_buffer);
        int process_message(char *buffer, int start_index, int end_index);
    };
}

#endif
