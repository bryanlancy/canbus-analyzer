#include "launcherwindow.hpp"
#include "mainwindow.hpp"
#include <FL/Fl.H>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>

#include <climits>

static int g_single_instance_lock_fd = -1;

namespace {

std::string get_executable_dir()
{
#ifdef __linux__
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0) return ".";
    buf[n] = '\0';
    char* last = strrchr(buf, '/');
    if (last) *last = '\0';
    return buf;
#else
    return ".";
#endif
}

std::string get_project_root()
{
    std::string exe_dir = get_executable_dir();
    if (exe_dir.empty() || exe_dir == ".") return ".";
    size_t last_slash = exe_dir.rfind('/');
    if (last_slash != std::string::npos && exe_dir.substr(last_slash + 1) == "build")
        return exe_dir.substr(0, last_slash);
    return exe_dir;
}

bool ensure_logs_dir(const std::string& project_root)
{
    std::string logs = project_root + "/logs";
    if (mkdir(logs.c_str(), 0755) == 0) return true;
    if (errno == EEXIST) return true;
    return false;
}

bool try_install_deps()
{
    if (geteuid() != 0 && (getenv("PKEXEC_UID") != nullptr || getenv("SUDO_UID") != nullptr))
        return true;
    const char* cmd = nullptr;
    if (access("/usr/bin/apt-get", X_OK) == 0)
        cmd = "pkexec apt-get install -y libfltk1.3 libsqlite3-0 2>/dev/null";
    else if (access("/usr/bin/dnf", X_OK) == 0)
        cmd = "pkexec dnf install -y fltk sqlite 2>/dev/null";
    if (!cmd) return true;
    int r = system(cmd);
    return (r == 0);
}

}  // namespace

bool try_acquire_single_instance()
{
    const char* dir = getenv("XDG_RUNTIME_DIR");
    std::string path;
    if (dir && dir[0]) {
        path = std::string(dir) + "/canbus-analyzer.lock";
    } else {
        path = "/tmp/canbus-analyzer-" + std::to_string(static_cast<unsigned>(getuid())) + ".lock";
    }
    int fd = open(path.c_str(), O_CREAT | O_RDWR, 0644);
    if (fd < 0)
        return true;  // allow run on error (e.g. permission)
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        if (errno == EWOULDBLOCK) {
            close(fd);
            return false;  // another instance holds the lock
        }
        close(fd);
        return true;
    }
    g_single_instance_lock_fd = fd;  // keep fd open for process lifetime
    return true;
}

LauncherWindow::LauncherWindow(int w, int h, int argc, char** argv)
    : Fl_Window(w, h, "CAN Bus Analyzer"),
      argc_(argc),
      argv_(argv)
{
    int margin = 20;
    status_box_ = new Fl_Box(margin, margin, w - 2 * margin, 80, "Checking...");
    status_box_->align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_WRAP | FL_ALIGN_INSIDE);
    status_box_->labelsize(12);
    start_btn_ = new Fl_Button(margin, 110, 120, 32, "Start");
    start_btn_->callback(on_start_cb, this);
    start_btn_->deactivate();
    end();
}

void LauncherWindow::run_checks()
{
    std::ostringstream msg;
    std::string project_root = get_project_root();
    if (project_root != "." && chdir(project_root.c_str()) == 0)
        msg << "Working directory: " << project_root << "\n";
    else if (project_root != ".")
        msg << "Note: could not change to project directory.\n";

    if (!ensure_logs_dir(project_root))
        msg << "Warning: could not create logs directory.\n";
    else
        msg << "Logs directory: OK\n";

#if defined(HAVE_SQLITE) && HAVE_SQLITE
    msg << "Database support: OK\n";
#else
    msg << "Database: not built-in (optional).\n";
#endif

    msg << "\nReady.";
    status_text_ = msg.str();
    status_box_->copy_label(status_text_.c_str());
    start_btn_->activate();
    status_box_->redraw();

    // Auto-start main application on next event loop tick
    Fl::add_timeout(0.0, auto_start_cb, this);
}

void LauncherWindow::auto_start_cb(void* p)
{
    if (p) static_cast<LauncherWindow*>(p)->on_start();
}

void LauncherWindow::on_start_cb(Fl_Widget*, void* p)
{
    static_cast<LauncherWindow*>(p)->on_start();
}

void LauncherWindow::on_start()
{
    MainWindow* main_win = new MainWindow(800, 500, "CAN Bus Analyzer");
    main_win->show(argc_, argv_);
    this->hide();
    delete this;
}
