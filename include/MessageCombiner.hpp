#pragma once

#include <queue>
#include <string>
#include <unordered_map>

namespace messages {
class MessageCombiner {
   public:
    MessageCombiner() {}

    void add_msg(std::string id, std::string msg) {
        queue_map_[id].emplace(msg);
    }

    std::string get_combined(std::string id) {
        std::string combined;
        auto block_queue = queue_map_[id];

        while (!block_queue.empty()) {
            combined.append(block_queue.front());
            block_queue.pop();
        } 

        return combined;
    }

   private:
    std::unordered_map<std::string, std::queue<std::string>> queue_map_; // If the rest of a message never comes we would have to remove from queue
};
}  // namespace messages