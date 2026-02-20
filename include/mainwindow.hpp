#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Browser.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Group.H>
#include <atomic>
#include <ctime>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "canmessage.hpp"
#include "logdatabase.hpp"
#include "message_queue.hpp"

namespace sm { class Serial_Manager; }

class MainWindow : public Fl_Window
{
public:
    MainWindow(int w, int h, const char* title = nullptr);
    ~MainWindow() override;

    void refresh_session_list();
    void refresh_live_view();
    void set_status(const std::string& text);
    void on_connection_found();

private:
    static void on_connect_cb(Fl_Widget*, void*);
    static void on_cancel_connect_cb(Fl_Widget*, void*);
    static void on_start_logging_cb(Fl_Widget*, void*);
    static void on_stop_logging_cb(Fl_Widget*, void*);
    static void on_disconnect_cb(Fl_Widget*, void*);
    static void on_timer_cb(void*);
    static void awake_connection_found(void*);
    static void awake_connection_failed(void*);

    void on_connect();
    void on_cancel_connect();
    void on_start_logging();
    void on_stop_logging();
    void on_disconnect();
    void on_timer();

    void listener_thread_func();

    Fl_Group* control_group_;
    Fl_Button* connect_btn_;
    Fl_Button* cancel_connect_btn_;
    Fl_Button* start_logging_btn_;
    Fl_Button* stop_logging_btn_;
    Fl_Button* disconnect_btn_;
    Fl_Box* status_box_;
    Fl_Browser* session_browser_;
    Fl_Text_Display* live_display_;
    Fl_Text_Buffer* live_buffer_;

    MessageQueue queue_;
    can::MessageGroup message_group_;
    LogDatabase db_;
    std::atomic<int64_t> current_session_id_;
    std::mutex serial_mutex_;
    std::unique_ptr<sm::Serial_Manager> serial_manager_;
    std::thread listener_thread_;
    std::atomic<bool> listener_running_;
    std::atomic<bool> connection_found_;
    std::atomic<time_t> search_start_time_;
    std::atomic<bool> cancel_search_requested_;
};

#endif
