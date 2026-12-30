#include <cassert>
#include <unistd.h>
#include <fcntl.h>
#include <order_book.hpp>
#include <client_mux.hpp>

std::optional<std::pair<int32_t, int32_t>> make_pipe() {
  int32_t pipe_fd[2];
  if (pipe2(pipe_fd, O_CLOEXEC) == -1) return std::nullopt;
  return std::make_pair(pipe_fd[0], pipe_fd[1]);
}

void close_pipe(std::optional<std::pair<int32_t, int32_t>> pipe) {
  if (pipe) {close(pipe->first); close(pipe->second);}
}

void exec_client(const std::string&path, int32_t in_fd, int32_t out_fd)  {
  dup2(in_fd, STDIN_FILENO);
  dup2(out_fd, STDOUT_FILENO);

  execl(path.c_str(), path.c_str(), nullptr);

  std::cerr << "Error in execution\n";
  _exit(EXIT_FAILURE);
}

// uint64_t get_id() {
//   static uint64_t id = 0;
//   return id++;
// }

std::optional<std::pair<pid_t, std::pair<int32_t, int32_t>>> ClientMux::open_channel(const std::string& path) {
  auto in_pipe = make_pipe();
  auto out_pipe = make_pipe();

  const pid_t pid = fork();
  if (!in_pipe || !out_pipe || pid == -1) {
    close_pipe(in_pipe); close_pipe(out_pipe);
    return std::nullopt;
  }

  else if (pid == 0) exec_client(path, out_pipe->first, in_pipe->second);

  close(in_pipe->second);
  close(out_pipe->first);

  fcntl(in_pipe->first, F_SETFL, O_NONBLOCK);
  auto channels = std::make_pair(in_pipe->first, out_pipe->second);
  return std::make_pair(pid, channels);
}

bool ClientMux::add_client(uint64_t id, const std::string& path) {
  assert(client_map.count(id) == 0);

  auto channel_opt = open_channel(path);
  if (!channel_opt) return false;
  Client client{id, channel_opt->first, (channel_opt->second).first, (channel_opt->second).second, ""};
  client_map[id] = client;
  return true;
}

Client* ClientMux::get_client(uint64_t client_id){
  auto it = client_map.find(client_id);
  return (it != client_map.end()) ? &(it->second) : nullptr;
}

std::optional<std::vector<std::string>> ClientMux::read_from_client(uint64_t client_id) {
  Client* client = get_client(client_id);
  if (!client) return std::nullopt;

  std::vector<std::string> messages;
  char tmp_buf[1024];
  size_t bytes_read = read(client->in_channel, tmp_buf, sizeof(tmp_buf));
  if (bytes_read == 0) return std::nullopt;

  else if (bytes_read == -1) return messages;

  printf("[%lu -> Engine] %s\n", client_id, (std::string(tmp_buf, bytes_read)).c_str());

  client->buf.append(tmp_buf, bytes_read);
  size_t pos = client->buf.find('\n');
  while (pos != std::string::npos) {
    messages.push_back(client->buf.substr(0, pos));
    client->buf.erase(0, pos + 1);
    pos = client->buf.find('\n');
  }

  return messages;
}


bool ClientMux::write_to_client(uint64_t client_id, const std::string& message) {
  Client* client = get_client(client_id);
  if (!client) return false;

  printf("[Engine -> %lu] %s\n", client_id, message.c_str());
  size_t bytes_written = write(client->out_channel, message.c_str(), message.size());
  return bytes_written == message.size();
}
