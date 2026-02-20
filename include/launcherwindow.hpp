#ifndef LAUNCHERWINDOW_H
#define LAUNCHERWINDOW_H

#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <string>

// Returns true if this process acquired the single-instance lock; false if another instance is running.
bool try_acquire_single_instance();

class LauncherWindow : public Fl_Window
{
public:
    LauncherWindow(int w, int h, int argc, char** argv);
    void run_checks();

private:
    static void on_start_cb(Fl_Widget*, void*);
    static void auto_start_cb(void*);
    void on_start();

    int argc_;
    char** argv_;
    Fl_Box* status_box_;
    Fl_Button* start_btn_;
    std::string status_text_;
};

#endif
