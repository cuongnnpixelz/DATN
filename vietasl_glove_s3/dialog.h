#pragma once
#include <cstdint>
#include <mutex>
#include <string>

namespace Dialog {
enum class Phase { Warmup, Ready, Signing, Speaking, Browser, Board, Processing, Avatar };
enum class Completion { None, Glove };
struct View {
  Phase phase = Phase::Warmup;
  unsigned rest = 0;
  uint32_t turn = 0;
  const char* prompt = "Giữ tay yên";
  std::string last;
  bool retry = false;
  bool liveAvatar = false;
  Completion completed = Completion::None;
  uint32_t completedAt = 0;
};
inline bool reply(Phase p) { return p >= Phase::Browser; }

// The sensor task, microphone task and display loop arbitrate on the same turn.
class Session {
  mutable std::mutex mutex;
  View state;
 public:
  View view() const { std::lock_guard<std::mutex> lock(mutex); return state; }
  uint32_t generation() const { std::lock_guard<std::mutex> lock(mutex); return state.turn; }
  Phase phase() const { std::lock_guard<std::mutex> lock(mutex); return state.phase; }
  bool streamsAvatar() const { std::lock_guard<std::mutex> lock(mutex); return state.liveAvatar; }
  uint32_t boardMic() const {
    std::lock_guard<std::mutex> lock(mutex);
    return state.phase == Phase::Board ? state.turn : 0;
  }
  bool glove(Phase phase, unsigned rest=0, const char* prompt="", const std::string* last=nullptr) {
    std::lock_guard<std::mutex> lock(mutex);
    if (reply(state.phase)) return false;
    state.retry = false;
    state.liveAvatar = false;
    state.phase = phase;
    state.completed = Completion::None;
    state.rest = rest;
    state.prompt = prompt;
    if (last) state.last = *last;
    return true;
  }
  bool claimGesture(uint32_t observed) {
    std::lock_guard<std::mutex> lock(mutex);
    if (state.turn != observed || (state.phase != Phase::Ready && state.phase != Phase::Signing)) return false;
    state.retry = false;
    state.liveAvatar = false;
    state.phase = Phase::Signing;
    state.completed = Completion::None;
    return true;
  }
  bool start(Phase initial) {
    std::lock_guard<std::mutex> lock(mutex);
    if (state.phase != Phase::Ready || (initial != Phase::Board && initial != Phase::Browser && initial != Phase::Processing)) return false;
    ++state.turn;
    state.retry = false;
    state.phase = initial;
    state.completed = Completion::None;
    state.prompt = "";
    return true;
  }
  bool advance(uint32_t turn, Phase from, Phase to) {
    std::lock_guard<std::mutex> lock(mutex);
    if (turn != state.turn || state.phase != from) return false;
    if (to == Phase::Avatar) state.liveAvatar = true;
    state.phase = to;
    return true;
  }
  void finishSpeech(bool played, uint32_t now) {
    std::lock_guard<std::mutex> lock(mutex);
    if (state.phase != Phase::Speaking) return;
    state.phase = Phase::Ready;
    state.completed = played ? Completion::Glove : Completion::None;
    state.completedAt = now;
    state.prompt = played ? "" : "Kiểm tra loa";
  }
  bool end(uint32_t turn, bool retry=false, bool keepAvatar=false) {
    std::lock_guard<std::mutex> lock(mutex);
    if (state.turn != turn || !reply(state.phase)) return false;
    ++state.turn;
    state.liveAvatar = keepAvatar && !retry && state.phase == Phase::Avatar;
    state.completed = Completion::None;
    state.phase = Phase::Ready;
    state.retry = retry;
    state.prompt = retry ? "Chưa nghe rõ · Nói lại" : "";
    return true;
  }
  void disconnect() {
    std::lock_guard<std::mutex> lock(mutex);
    if (!reply(state.phase) && !state.liveAvatar) return;
    ++state.turn;
    state.liveAvatar = false;
    state.completed = Completion::None;
    state.phase = Phase::Ready;
    state.retry = false;
    state.prompt = "";
  }
};
extern Session session;
} // namespace Dialog
