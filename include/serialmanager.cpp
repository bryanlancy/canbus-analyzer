#include <iostream>
#include <fstream>
#include <string>
#include <chrono>
#include <thread>
#include <cstring>
#include <ctime>
#include <fcntl.h>   // Contains file controls like O_RDWR
#include <errno.h>   // Error integer and strerror() function
#include <termios.h> // Contains POSIX terminal control definitions
#include <unistd.h>  // write(), read(), close()
#include "serialmanager.hpp"

enum message_status
{
    CLOSE_CONNECTION,
    ERROR_PROCESSING,
    SUCCESS_PROCESSING
};

// TODO serial buffer break down on slow reads, related to current shitty process
//  use the return from read (n), to create a buffer limit the amount read

namespace sm
{
    // Constructor

    // Create a new Serial manager and search for the target device
    //
    // Searches for devices at the path with the following format:
    // '/dev/ACM#', where '#' is replaced with an integer between p_min and p_max
    //
    // Params
    // p_min - Minimum index when searching for devices
    // p_max - Maximum index when searching for devices
    // s_max - Maximum amount of time (in seconds) to search for the target device
    // r_max - Maximum number of times to retry the search
    // tdm - Expected initial response when connecting to device for target confirmation
    Serial_Manager::Serial_Manager(int p_min = 0, int p_max = 10, int s_max = 30, int r_max = 3, std::string tdm = "CAN init ok!")
    {
        serial_port = -1; // init to -1 because we haven't found device yet
        serial_idx_min = p_min;
        serial_idx_max = p_max;
        search_time_max_seconds = s_max;
        search_max_retries = r_max;
        start_delay = 2;
        message_start_char = '<';
        message_end_char = '>';
        message_tag_char_count = 2;
        serial_buffer_size = 1024;
        buffer_read_index = serial_buffer_size; // init to 64 to account starting empty previus_read_buf

        close_message = "9999999999";
        previous_read_buf = new char[serial_buffer_size];

        // Fill previous read buffer, fixes issue..but still a shitty process
        for (int i = 0; i < serial_buffer_size; i++)
        {
            previous_read_buf[i] = '1';
        }

        // Setup logger for logfile
        char log_filename[50];
        time_t now;
        std::time(&now);
        strftime(log_filename, 50, "../logs/%m-%d-%Y %T.txt", localtime(&now));
        logger.open(log_filename, std::ios_base::app); // append instead of overwrite
        find_target_device_port(tdm);
    };

    // ----- Public Methods ---------------------------

    // Close serial connection.
    void Serial_Manager::close_connection()
    {
        close(serial_port);
        current_connection_path = "";
        serial_port = -1; // Set to -1 to indicate no connection

        std::cout << "Connection closed.\n\n";
        logger << "Connection closed.\n\n";
    };

    bool Serial_Manager::has_connection()
    {
        if (serial_port < 0)
        {
            return false;
        }
        return true;
    };

    // Listen to serial connection if target device has been found
    void Serial_Manager::listen_connection()
    {
        std::cout << "Listening to connection...\n\n";
        logger << "Listening to connection...\n\n";

        // Continue to read connection while connection is open
        // A close request will set serial_port to -1 and break this loop
        while (serial_port >= 0)
        {
            // Allocate memory for read buffer

            char read_buf[serial_buffer_size];

            // Read incoming data
            int n = read(serial_port, &read_buf, serial_buffer_size);
            std::cout << "Size: " << n << "\n";
            // Less than 0 indicates error reading
            if (n < 0)
            {
                printf("Error reading: %s", strerror(errno));
            }
            else
            {
                read_serial_buffer(read_buf);
            }
        }
    };

    // ----- Private Methods --------------------------

    // Testing Only
    std::string Serial_Manager::print_index_position(int index)
    {
        std::string spacer = "";
        std::string text = "Index Position -->  ";
        for (int i = 0; i < index - text.length(); i++)
        {
            spacer = spacer + " ";
        }
        return "  " + spacer + text + "|\n";
    }

    // Configure tty for serial communication
    void Serial_Manager::config_serial(termios &tty)
    {
        tty.c_cflag &= ~PARENB;        // Clear parity bit, disabling parity
        tty.c_cflag &= ~CSTOPB;        // Clear stop field, only one stop bit used in communication
        tty.c_cflag &= ~CSIZE;         // Clear all the size bits
        tty.c_cflag |= CS8;            // 8 bits per byte
        tty.c_cflag &= ~CRTSCTS;       // Disable RTS/CTS hardware flow control
        tty.c_cflag |= CREAD | CLOCAL; // Turn on READ & ignore ctrl lines (CLOCAL = 1)
        tty.c_lflag &= ~ICANON;
        tty.c_lflag &= ~ECHO;                                                        // Disable echo
        tty.c_lflag &= ~ECHOE;                                                       // Disable erasure
        tty.c_lflag &= ~ECHONL;                                                      // Disable new-line echo
        tty.c_lflag &= ~ISIG;                                                        // Disable interpretation of INTR, QUIT and SUSP
        tty.c_iflag &= ~(IXON | IXOFF | IXANY);                                      // Turn off s/w flow ctrl
        tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL); // Disable any special handling of received bytes
        tty.c_oflag &= ~OPOST;                                                       // Prevent special interpretation of output bytes (e.g. newline chars)
        tty.c_oflag &= ~ONLCR;                                                       // Prevent conversion of newline to carriage return/line feed
        tty.c_cc[VTIME] = 10;                                                        // Wait for up to 1s (10 deciseconds), returning as soon as any data is received.
        tty.c_cc[VMIN] = 0;
        // Set in/out baud rate to be 115200
        cfsetspeed(&tty, B115200);
    };

    // Search for target device in range of paths
    void Serial_Manager::find_target_device_port(std::string target_device_message)
    {
        int attempt = 0;
        // Retry search multiple times with short delay between attempts
        while (attempt < search_max_retries && serial_port < 0)
        {
            char attempt_status[60];
            sprintf(attempt_status, "Searching for port target device is using. Attempt %d/%d\n", attempt + 1, search_max_retries);
            std::cout << attempt_status;
            logger << attempt_status;

            int serial_port_search_index = serial_idx_min;
            int start_time = std::time(nullptr); // Create timestamp at time of search start

            // Loop through ports to find target device
            while (serial_port < 0 && (std::time(nullptr) - start_time + 1 <= search_time_max_seconds))
            {

                // Format path to device
                sprintf(str_serial_port, "/dev/ttyACM%d", serial_port_search_index);
                // Try to open connection at port
                serial_port = open(str_serial_port, O_RDWR);

                // Check open result
                // serial_port than 0 indicates no device or error connecting
                if (serial_port < 0)
                {
                    // Ignore this error, indicates no device found
                    if (errno != 2)
                    {
                        logger << "Error " << errno << " from open: " << strerror(errno) << "\n";
                    }

                    cycle_ports(serial_port_search_index);
                    continue;
                }

                // Device was found, open connection and check for target_message
                sleep(start_delay); // Delay to allow connection to open
                struct termios tty;

                // Config connection, must get attr first, and check for error
                if (tcgetattr(serial_port, &tty) != 0)
                {
                    logger << "Error " << errno << " from tcgetattr: " << strerror(errno) << "\n";
                    cycle_ports(serial_port_search_index);
                    continue;
                }

                // Apply custom config and save tty settings, and check for error
                config_serial(tty);
                if (tcsetattr(serial_port, TCSANOW, &tty) != 0)
                {
                    printf("Error %i from tcsetattr: %s\n", errno, strerror(errno));
                    cycle_ports(serial_port_search_index);
                    continue;
                }

                // Allocate memory for read buffer
                char read_buf[target_device_message.length()];
                int n = read(serial_port, &read_buf, sizeof(read_buf));

                // Less than 0 indicates error reading
                if (n < 0)
                {
                    printf("Error reading: %s", strerror(errno));
                }

                // Convert response buffer to string
                std::string read_string(read_buf, target_device_message.length());
                // If expected message is not received from device,
                if (!target_device_message.compare(read_string) == 0)
                {
                    std::cout << "\nDid not receive target message\n";
                    std::cout << "Received: " << read_string << "\n";
                    close_connection();
                    cycle_ports(serial_port_search_index);
                }
            }

            // If max time is reached and device has still not been found
            if (std::time(nullptr) - start_time + 1 > search_time_max_seconds && serial_port < 0)
            {
                std::cout << "Search Ended: Max time of " << search_time_max_seconds << " seconds was reached.\n\n";
                logger << "Search Ended: Max time of " << search_time_max_seconds << " seconds was reached.\n";
            }

            if (serial_port >= 0)
            {
                std::cout << "\nTarget device found at '" << str_serial_port << "'\n";
                logger << "\nTarget device found at '" << str_serial_port << "'\n";
                current_connection_path = str_serial_port;
                // allow serial connection to start before reading
                sleep(2);
                return;
            }

            close_connection();
            if (++attempt < search_max_retries)
            {
                sleep(5); // pause to allow arduino to settle?
            }
        }
    };

    // Cycle to next path to search for device
    void Serial_Manager::cycle_ports(int &idx)
    {
        // Cycle through ports within defined range
        if (++idx > serial_idx_max)
        {
            idx = serial_idx_min;
        }
        return;
    };

    // Returns the index right after the target has been found, -1 if not found
    int Serial_Manager::find_tag(char *buffer, int buffer_size, int &i, char target, int target_count)
    {
        int current_count = 0;
        while (i < buffer_size)
        {
            char current = buffer[i];

            // If current char matches target char
            if (current == target)
            {
                current_count++;
            }
            // If current char doesn't match target char and count is more than 0 indicates a partial tag
            else if (current_count > 0)
            {
                std::cout << "Partial Found - Bad data!\n";
                logger << "Partial Found - Bad data!\n";
                return -1;
            }

            if (current_count == target_count)
            {
                current_count = 0;
                if (target == message_start_char)
                {
                    // If target is message start return index of char after current
                    return ++i;
                }
                else if (target == message_end_char)
                {
                    // if target is message end return index before first char found
                    return i - message_tag_char_count + 1;
                }
            }
            // Increment i and check for partial at end of buffer
            if (++i >= buffer_size && current_count > 0)
            {
                // If at end of buffer and current count is greater than 0
                // partial tag found and rest of message might be in next buffer read
                return -1;
            }
        }
        return -1;
    }

    int Serial_Manager::process_message(char *buffer, int start_index, int end_index)
    {

        int buffer_size = end_index - start_index;

        // Get message
        char message[buffer_size];
        strncpy(message, buffer + start_index, buffer_size);
        message[buffer_size] = 0;
        std::cout << "Message: " << message << "\n";
        logger << "Message: " << message << "\n";

        // Clear message from buffer to avoid repeat reads of same message
        int start = start_index - message_tag_char_count;
        int end = start_index + buffer_size + message_tag_char_count;
        for (int i = start; i < end; i++)
        {
            buffer[i] = '1';
        }

        if (strcmp(message, close_message) == 0)
        {
            return CLOSE_CONNECTION;
        }

        // Set starting index for next read
        // Subtract buffer size to account for multiple reads
        buffer_read_index = end - serial_buffer_size;

        return SUCCESS_PROCESSING;
    };

    // Read incoming data
    // If close request is received, it will close connection and reset associated variables
    int Serial_Manager::read_serial_buffer(char *serial_buffer)
    {
        int temp_buffer_size = serial_buffer_size * 2;
        char temp_buf[temp_buffer_size];
        strcpy(temp_buf, previous_read_buf);
        strcat(temp_buf, serial_buffer);
        std::string message = "";

        // Debugging only
        // logger << print_index_position(buffer_read_index);

        // Save data to log file before any editing is done
        // std::cout << "- " << temp_buf;
        logger << "- " << temp_buf;

        int i = buffer_read_index;
        while (i < (temp_buffer_size))
        {
            int start_index = find_tag(temp_buf, temp_buffer_size, i, message_start_char, message_tag_char_count);

            // Could not find message start tag
            if (start_index == -1)
            {
                continue;
            }
            int end_index = find_tag(temp_buf, temp_buffer_size, i, message_end_char, message_tag_char_count);
            // Could not find message end tag
            if (end_index == -1)
            {
                continue;
            }
            // Process text between tags

            int message_result = process_message(temp_buf, start_index, end_index);
            if (message_result == ERROR_PROCESSING)
            {
                char error_message[50];
                sprintf(error_message, "Error processing message between index %d and %d.\n", start_index, end_index);
                std::cout << error_message;
                logger << error_message;
                return 0;
            }
            if (message_result == CLOSE_CONNECTION)
            {
                std::cout << "\nClose connection request received.\n";
                logger << "\nClose connection request received.\n";
                close_connection();
                return 0;
            }
        }
        strncpy(previous_read_buf, temp_buf + serial_buffer_size, serial_buffer_size);

        return 0;
    };
}
