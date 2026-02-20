#ifndef CAN_MESSAGE_H
#define CAN_MESSAGE_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace can {

struct CanMessage {
    double timestamp;           // seconds (e.g. 12345.678)
    uint32_t id;                // CAN ID
    uint8_t frame_type;         // 0x00 std data, 0x02 ext, 0x30 std remote, 0x32 ext remote
    uint8_t len;                // data length (0-8)
    std::vector<uint8_t> data;  // payload
};

// Parses Arduino format: "timestamp_ms,id_8hex,type_2hex,len,byte0 byte1 ..."
// Returns true and fills msg on success.
bool parse_message(const std::string& raw, CanMessage& msg);

// Groups messages by CAN ID and retains full history per ID.
class MessageGroup {
public:
    void add(const CanMessage& msg);
    // Summary line for one ID: "ID 0x123 (N msgs), last: ..."
    std::string summary_for_id(uint32_t id) const;
    void write_summary_to_stdout(std::ostream& out) const;
    const std::map<uint32_t, std::vector<CanMessage>>& groups() const { return by_id_; }

private:
    std::map<uint32_t, std::vector<CanMessage>> by_id_;
};

}  // namespace can

#endif
