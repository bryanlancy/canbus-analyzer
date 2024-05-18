#include "Arduino.h"
#include "canbus-parser.hpp"

Canbus_Analyzer::Canbus_Analyzer(String i_m, String c_m)
{
    init_message = i_m;
    close_message = c_m;
};
void Canbus_Analyzer::print_to_serial(String m)
{
    String m_start = "<<";
    String m_end = ">>";
    Serial.print(m_start + m + m_end);
};

void Canbus_Analyzer::print_init_message()
{
    Serial.print(init_message);
};
void Canbus_Analyzer::print_close_message()
{
    print_to_serial(close_message);
};
