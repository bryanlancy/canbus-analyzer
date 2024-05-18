#include "Arduino.h"

class Canbus_Analyzer
{
public:
    Canbus_Analyzer(String i_m, String c_m);
    void print_to_serial(String m);
    void print_init_message();
    void print_close_message();

private:
    String init_message;
    String close_message;
};
