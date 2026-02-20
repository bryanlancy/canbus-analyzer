#include "canmessage.hpp"
#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace can {

namespace {

// Split string by delimiter; empty trailing token allowed if ends with delim.
void split(const std::string& s, char delim, std::vector<std::string>& out) {
    out.clear();
    std::istringstream iss(s);
    std::string part;
    while (std::getline(iss, part, delim)) {
        out.push_back(part);
    }
}

bool parse_hex_byte(const std::string& s, uint8_t& out) {
    if (s.size() != 2) return false;
    unsigned int v;
    if (sscanf(s.c_str(), "%02X", &v) != 1) return false;
    out = static_cast<uint8_t>(v & 0xFF);
    return true;
}

}  // namespace

bool parse_message(const std::string& raw, CanMessage& msg) {
    std::vector<std::string> parts;
    split(raw, ',', parts);
    // Need at least: timestamp, id, type, len [, data]
    if (parts.size() < 4) return false;

    double ts = 0.0;
    if (sscanf(parts[0].c_str(), "%lf", &ts) != 1) return false;
    msg.timestamp = ts;

    unsigned int id_val = 0;
    if (sscanf(parts[1].c_str(), "%08X", &id_val) != 1) return false;
    msg.id = static_cast<uint32_t>(id_val);

    unsigned int type_val = 0;
    if (sscanf(parts[2].c_str(), "%02X", &type_val) != 1) return false;
    msg.frame_type = static_cast<uint8_t>(type_val & 0xFF);

    int len = 0;
    if (sscanf(parts[3].c_str(), "%d", &len) != 1 || len < 0 || len > 8) return false;
    msg.len = static_cast<uint8_t>(len);

    msg.data.clear();
    if (parts.size() >= 5 && len > 0) {
        std::vector<std::string> bytes;
        split(parts[4], ' ', bytes);
        for (const auto& b : bytes) {
            if (b.empty()) continue;
            uint8_t byte;
            if (!parse_hex_byte(b, byte)) return false;
            msg.data.push_back(byte);
            if (msg.data.size() >= static_cast<size_t>(len)) break;
        }
        if (msg.data.size() != static_cast<size_t>(len)) return false;
    }
    return true;
}

void MessageGroup::add(const CanMessage& msg) {
    by_id_[msg.id].push_back(msg);
}

std::string MessageGroup::summary_for_id(uint32_t id) const {
    auto it = by_id_.find(id);
    if (it == by_id_.end()) return "";
    const std::vector<CanMessage>& msgs = it->second;
    size_t n = msgs.size();
    const CanMessage& last = msgs.back();
    std::ostringstream os;
    os << "ID 0x" << std::hex << id << std::dec << " (" << n << " msg" << (n != 1 ? "s" : "") << ")";
    os << ", last: [";
    for (size_t i = 0; i < last.data.size(); ++i) {
        if (i) os << " ";
        os << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned>(last.data[i]);
    }
    os << std::dec << "]";
    return os.str();
}

void MessageGroup::write_summary_to_stdout(std::ostream& out) const {
    for (const auto& p : by_id_) {
        out << summary_for_id(p.first) << "\n";
    }
}

}  // namespace can
