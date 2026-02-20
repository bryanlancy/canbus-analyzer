#include "mainwindow.hpp"
#include "serialmanager.hpp"
#include <FL/Fl.H>
#include <sstream>
#include <iomanip>
#include <sys/stat.h>

static const int SERIALIDX_MIN = 0;
static const int SERIALIDX_MAX = 10;
static const int SEARCHTIME_SEC_MAX = 10;
static const int SEARCH_MAX_RETRIES = 3;
static const int MAX_MESSAGE_SIZE = 64;

MainWindow::MainWindow(int w, int h, const char* title)
    : Fl_Window(w, h, title ? title : "CAN Bus Analyzer"),
      current_session_id_(-1),
      listener_running_(false),
      connection_found_(false),
      search_start_time_(0),
      cancel_search_requested_(false)
{
    int margin = 10;
    int btn_h = 28;
    int btn_w = 100;
    int gap = 10;
    int y = margin;

    control_group_ = new Fl_Group(margin, y, w - 2 * margin, btn_h + margin);
    connect_btn_ = new Fl_Button(margin, y, btn_w, btn_h, "Connect");
    connect_btn_->callback(on_connect_cb, this);
    cancel_connect_btn_ = new Fl_Button(margin + btn_w + gap, y, btn_w, btn_h, "Cancel");
    cancel_connect_btn_->callback(on_cancel_connect_cb, this);
    cancel_connect_btn_->deactivate();
    start_logging_btn_ = new Fl_Button(margin + 2 * (btn_w + gap), y, btn_w, btn_h, "Start logging");
    start_logging_btn_->callback(on_start_logging_cb, this);
    start_logging_btn_->deactivate();
    stop_logging_btn_ = new Fl_Button(margin + 3 * (btn_w + gap), y, btn_w, btn_h, "Stop logging");
    stop_logging_btn_->callback(on_stop_logging_cb, this);
    stop_logging_btn_->deactivate();
    disconnect_btn_ = new Fl_Button(margin + 4 * (btn_w + gap), y, btn_w, btn_h, "Disconnect");
    disconnect_btn_->callback(on_disconnect_cb, this);
    disconnect_btn_->deactivate();
    control_group_->end();

    y += btn_h + margin * 2;
    status_box_ = new Fl_Box(margin, y, w - 2 * margin, 22, "Status: Ready");
    status_box_->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    y += 28;

    int list_w = 280;
    session_browser_ = new Fl_Browser(margin, y, list_w, h - y - margin);
    session_browser_->type(FL_MULTI_BROWSER);

    live_buffer_ = new Fl_Text_Buffer();
    live_display_ = new Fl_Text_Display(margin + list_w + margin, y, w - list_w - 2 * margin - margin, h - y - margin);
    live_display_->buffer(live_buffer_);
    live_display_->textfont(FL_COURIER);
    live_buffer_->text("Live CAN messages (grouped by ID)\n");

    resizable(live_display_);
    end();

    refresh_session_list();
    Fl::add_timeout(0.2, on_timer_cb, this);
}

MainWindow::~MainWindow()
{
    Fl::remove_timeout(on_timer_cb, this);
    on_disconnect();
    if (listener_thread_.joinable())
        listener_thread_.join();
}

void MainWindow::set_status(const std::string& text)
{
    status_box_->copy_label(("Status: " + text).c_str());
    status_box_->redraw();
}

void MainWindow::refresh_session_list()
{
    session_browser_->clear();
    session_browser_->add("Sessions");
    if (db_.is_open()) {
        auto sessions = db_.get_sessions();
        for (const auto& s : sessions) {
            std::ostringstream line;
            line << "[" << s.id << "] " << s.started_at;
            if (!s.ended_at.empty()) line << " - " << s.ended_at;
            line << " " << s.device_path;
            session_browser_->add(line.str().c_str());
        }
    } else {
        session_browser_->add("(Open DB to see sessions)");
    }
    session_browser_->redraw();
}

void MainWindow::refresh_live_view()
{
    std::ostringstream os;
    os << "Live CAN messages (grouped by ID)\n\n";
    const auto& g = message_group_.groups();
    for (const auto& p : g)
        os << message_group_.summary_for_id(p.first) << "\n";
    live_buffer_->text(os.str().c_str());
    live_display_->redraw();
}

void MainWindow::on_connection_found()
{
    connect_btn_->deactivate();
    cancel_connect_btn_->deactivate();
    start_logging_btn_->activate();
    disconnect_btn_->activate();
    set_status("Connected");
}

void MainWindow::on_connect_cb(Fl_Widget*, void* p)
{
    static_cast<MainWindow*>(p)->on_connect();
}

void MainWindow::on_cancel_connect_cb(Fl_Widget*, void* p)
{
    static_cast<MainWindow*>(p)->on_cancel_connect();
}

void MainWindow::on_start_logging_cb(Fl_Widget*, void* p)
{
    static_cast<MainWindow*>(p)->on_start_logging();
}

void MainWindow::on_stop_logging_cb(Fl_Widget*, void* p)
{
    static_cast<MainWindow*>(p)->on_stop_logging();
}

void MainWindow::on_disconnect_cb(Fl_Widget*, void* p)
{
    static_cast<MainWindow*>(p)->on_disconnect();
}

void MainWindow::on_timer_cb(void* p)
{
    static_cast<MainWindow*>(p)->on_timer();
    Fl::repeat_timeout(0.2, on_timer_cb, p);
}

void MainWindow::awake_connection_found(void* p)
{
    if (p) static_cast<MainWindow*>(p)->on_connection_found();
}

void MainWindow::awake_connection_failed(void* p)
{
    if (p) {
        MainWindow* w = static_cast<MainWindow*>(p);
        w->set_status("Device not found");
        w->connect_btn_->activate();
        w->cancel_connect_btn_->deactivate();
    }
}

void MainWindow::listener_thread_func()
{
    auto sm = std::make_unique<sm::Serial_Manager>(
        SERIALIDX_MIN, SERIALIDX_MAX, SEARCHTIME_SEC_MAX, SEARCH_MAX_RETRIES,
        MAX_MESSAGE_SIZE, "CAN init ok!", false);
    sm->set_can_message_callback([this](const can::CanMessage& msg) {
        queue_.push(msg, current_session_id_.load());
    });
    auto cancel_check = [this]() { return cancel_search_requested_.load(); };
    sm->find_target_device_port("CAN init ok!", cancel_check);
    if (!sm->has_connection()) {
        Fl::awake(awake_connection_failed, this);
        listener_running_ = false;
        return;
    }
    connection_found_ = true;
    {
        std::lock_guard<std::mutex> lock(serial_mutex_);
        serial_manager_ = std::move(sm);
    }
    Fl::awake(awake_connection_found, this);
    serial_manager_->listen_connection();
    {
        std::lock_guard<std::mutex> lock(serial_mutex_);
        serial_manager_.reset();
    }
    listener_running_ = false;
}

void MainWindow::on_connect()
{
    if (listener_running_) return;
    connection_found_ = false;
    cancel_search_requested_ = false;
    search_start_time_ = time(nullptr);
    set_status("Searching... 0:00");
    connect_btn_->deactivate();
    cancel_connect_btn_->activate();
    listener_running_ = true;
    listener_thread_ = std::thread(&MainWindow::listener_thread_func, this);
}

void MainWindow::on_cancel_connect()
{
    if (!listener_running_ || connection_found_) return;
    cancel_search_requested_ = true;
    cancel_connect_btn_->deactivate();
}

void MainWindow::on_start_logging()
{
    if (!db_.is_open()) {
        (void)mkdir("logs", 0755);
        std::string path = "logs/canbus_sessions.db";
        if (!db_.open(path)) {
            set_status("Failed to open DB");
            return;
        }
    }
    std::string device_path;
    {
        std::lock_guard<std::mutex> lock(serial_mutex_);
        if (serial_manager_)
            device_path = serial_manager_->get_connection_path();
    }
    int64_t sid = db_.create_session(device_path);
    if (sid < 0) {
        set_status("Failed to create session");
        return;
    }
    current_session_id_ = sid;
    start_logging_btn_->deactivate();
    stop_logging_btn_->activate();
    set_status("Logging...");
}

void MainWindow::on_stop_logging()
{
    int64_t sid = current_session_id_.load();
    if (sid >= 0) {
        db_.end_session(sid);
        current_session_id_ = -1;
    }
    stop_logging_btn_->deactivate();
    start_logging_btn_->activate();
    refresh_session_list();
    set_status("Logging stopped");
}

void MainWindow::on_disconnect()
{
    {
        std::lock_guard<std::mutex> lock(serial_mutex_);
        if (serial_manager_)
            serial_manager_->close_connection();
    }
    if (listener_thread_.joinable())
        listener_thread_.join();
    connect_btn_->activate();
    start_logging_btn_->deactivate();
    stop_logging_btn_->deactivate();
    disconnect_btn_->deactivate();
    set_status("Disconnected");
}

void MainWindow::on_timer()
{
    if (listener_running_ && !connection_found_) {
        time_t start = search_start_time_.load();
        if (start != 0) {
            time_t elapsed = time(nullptr) - start;
            char buf[64];
            snprintf(buf, sizeof(buf), "Searching... %ld:%02ld", elapsed / 60, elapsed % 60);
            set_status(buf);
        }
    }
    QueuedCanMessage q;
    while (queue_.pop(q)) {
        message_group_.add(q.msg);
        if (q.session_id >= 0 && db_.is_open())
            db_.insert_message(q.session_id, q.msg);
    }
    refresh_live_view();
}
