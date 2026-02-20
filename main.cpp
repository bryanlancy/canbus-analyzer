#ifdef HAVE_FLTK
#include "include/launcherwindow.hpp"
#include <FL/Fl.H>
#include <FL/fl_ask.H>
#endif
#include "include/serialmanager.hpp"
#include <iostream>

#define SERIALIDX_MIN 0
#define SERIALIDX_MAX 10
#define SEARCHTIME_SEC_MAX 10
#define SEARCH_MAX_RETRIES 3
#define MAX_MESSAGE_SIZE 64

int main(int argc, char** argv)
{
#ifdef HAVE_FLTK
  Fl::lock();
  if (!try_acquire_single_instance()) {
    fl_alert("Another instance of CAN Bus Analyzer is already running.");
    return 1;
  }
  LauncherWindow* launcher = new LauncherWindow(400, 180, argc, argv);
  launcher->show(argc, argv);
  launcher->run_checks();
  return Fl::run();
#else
  (void)argc;
  (void)argv;
  system("clear");
  sm::Serial_Manager serial_manager(SERIALIDX_MIN, SERIALIDX_MAX, SEARCHTIME_SEC_MAX, SEARCH_MAX_RETRIES, MAX_MESSAGE_SIZE, "CAN init ok!");
  if (serial_manager.has_connection()) {
    serial_manager.listen_connection();
  } else {
    std::cout << "Failed to find target device.\n";
  }
  return 0;
#endif
}
