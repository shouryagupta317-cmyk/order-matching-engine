#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct Client{
  uint64_t id;
  pid_t pid;
  int32_t in_channel;
  int32_t out_channel;
  std::string buf;
};

class ClientMux{
  std::unordered_map<uint64_t, Client> client_map;
  public:
    bool add_client(uint64_t id, const std::string& path);
    bool write_to_client(uint64_t client_id, const std::string& message);
    std::optional<std::vector<std::string>> read_from_client(uint64_t client_id);
  private:
    Client* get_client(uint64_t client_id);
    std::optional<std::pair<pid_t, std::pair<int32_t, int32_t>>> open_channel (const std::string& path);
};
