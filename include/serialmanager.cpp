#include <iostream>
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

namespace sm
{
    // Constructor

    // Create a new Serial manager and search for the target device
    //
    // Searches for devices at the path with the following format:
    // '/dev/ACM#', where '#' is replaced with an integer
    //
    // Params
    // p_min - Minimum index when searching for devices
    // p_max - Maximum index when searching for devices
    // s_max - Maximum amount of time (in seconds) to search for the target device
    // tdm - Expected initial response when connecting to device for target confirmation
    Serial_Manager::Serial_Manager(int p_min = 0, int p_max = 10, int s_max = 30, std::string tdm = "CAN init ok!")
    {
        serial_port = -1; // init to -1 because we haven't found device yet
        serial_idx_min = p_min;
        serial_idx_max = p_max;
        search_time_max_seconds = s_max;

        find_target_device_port(tdm);
    };

    // ----- Public Methods ---------------------------

    // Close serial connection.
    void Serial_Manager::close_connection()
    {
        close(serial_port);
    };

    // TODO Save received data to log file
    // TODO Listen for keyboard input for clean exit
    // Listen to serial connection if target device has been found
    void Serial_Manager::listen_connection()
    {
        if (serial_port < 0)
        {
            return;
        }

        std::cout << "Listening to connection...\n";

        while (true)
        {

            // Allocate memory for read buffer
            char read_buf[12];

            int n = read(serial_port, &read_buf, sizeof(read_buf));
            if (n < 0)
            {
                printf("Error reading: %s", strerror(errno));
                // return;
            }
            else
            {
                std::cout << "Message Received:" << read_buf << "\n";
            }
        }

        // Convert response buffer to string
        // std::string read_string(read_buf, target_device_message.length());
    }

    // ----- Private Methods --------------------------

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

        std::cout << "Searching for port target device is using...\n";

        int idxSerialPortIndex = serial_idx_min;
        int start_time = std::time(nullptr); // Create timestamp at time of search start
        while (serial_port < 0 && (std::time(nullptr) - start_time + 1 <= search_time_max_seconds))
        {

            // Format path to device
            sprintf(strSerialPort, "/dev/ttyACM%d", idxSerialPortIndex);

            // Try to open connection at port
            serial_port = open(strSerialPort, O_RDWR);

            // Check for errors
            if (serial_port < 0 && errno != 2)
            {
                printf("Error %i from open: %s\n", errno, strerror(errno));
            }
            // Device was found
            else
            {
                // If device was found read serial output
                struct termios tty;
                if (tcgetattr(serial_port, &tty) != 0)
                {
                    printf("Error %i from tcgetattr: %s\n", errno, strerror(errno));
                    cycle_ports(idxSerialPortIndex);

                    //? Slight delay to allow arduino startup
                    std::this_thread::sleep_until(std::chrono::system_clock::now() + std::chrono::milliseconds(500));
                    continue;
                }
                config_serial(tty);

                // Save tty settings, also checking for error
                if (tcsetattr(serial_port, TCSANOW, &tty) != 0)
                {
                    printf("Error %i from tcsetattr: %s\n", errno, strerror(errno));
                }

                // Allocate memory for read buffer
                char read_buf[target_device_message.length()];

                int n = read(serial_port, &read_buf, sizeof(read_buf));
                if (n < 0)
                {
                    printf("Error reading: %s", strerror(errno));
                    // return 1;
                }

                // Convert response buffer to string
                std::string read_string(read_buf, target_device_message.length());
                // If expected message is not received from device
                if (!target_device_message.compare(read_string) == 0)
                {
                    serial_port = -1;
                }
            }

            cycle_ports(idxSerialPortIndex);
        }

        // If max time is reached and device has still not been found
        if (std::time(nullptr) - start_time + 1 > search_time_max_seconds && serial_port < 0)
        {
            std::cout << "Search ended because max time of " << search_time_max_seconds << " seconds was reached.";
        }

        if (serial_port >= 0)
        {
            std::cout << "Target device found at '" << strSerialPort << "'\n";
        }
    };

    // TODO Remove function, move cycling to end of search loop
    // Cycle to next path to search for device
    void Serial_Manager::cycle_ports(int &idx)
    {
        // Cycle through ports within defined range
        if (++idx > serial_idx_max)
        {
            idx = serial_idx_min;
        }
        return;
    }
}
