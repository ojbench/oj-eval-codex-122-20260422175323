// Implementation for Problem 122 - Memo
// This header defines Event hierarchy and Memo simulator as described.

#ifndef SRC_HPP
#define SRC_HPP

#include <stdexcept>
#include <string>
#include <vector>
#include <iostream>

// Base Event class
class Event {
public:
  Event() = delete;
  Event(const std::string &name, int deadline)
      : name_(name), deadline_(deadline), complete_(false) {}

  Event(const Event &) = delete;
  Event(Event &&) = delete;
  Event &operator=(const Event &) = delete;
  Event &operator=(Event &&) = delete;
  virtual ~Event() = default;

  const std::string &GetName() const { return name_; }
  void SetComplete() { complete_ = true; }
  bool IsComplete() const { return complete_; }
  int GetDeadline() const { return deadline_; }

  virtual std::string GetNotification(int n) const = 0;

private:
  std::string name_;
  int deadline_;
  bool complete_;
};

class NormalEvent final : public Event {
public:
  NormalEvent(const std::string &name, int deadline) : Event(name, deadline) {}

  std::string GetNotification(int n) const override {
    if (n != 0) {
      throw std::runtime_error(
          "Notification argument is invalid for Normal Events!");
    }
    return "Normal Event \"" + GetName() + "\" is over.";
  }
};

class NotifyBeforeEvent final : public Event {
public:
  NotifyBeforeEvent(const std::string &name, int deadline, int notify_time)
      : Event(name, deadline), notify_time_(notify_time) {}

  int GetNotifyTime() const { return notify_time_; }

  std::string GetNotification(int n) const override {
    if (n == 0) {
      return "Notify Before Event \"" + GetName() +
             "\" is about to end. Please hurry!";
    }
    if (n == 1) {
      return "Notify Before Event \"" + GetName() + "\" is over.";
    }
    throw std::runtime_error(
        "Notification argument is invalid for Notify Before Events!");
  }

private:
  int notify_time_;
};

class NotifyLateEvent : public Event {
public:
  NotifyLateEvent(const std::string &name, int deadline, int frequency)
      : Event(name, deadline), frequency_(frequency) {}

  int GetFrequency() const { return frequency_; }

  std::string GetNotification(int n) const override {
    if (n == 0) {
      return "Notify Late Event \"" + GetName() + "\" is over.";
    }
    if (n > 0) {
      return "Notify Late Event \"" + GetName() + "\" is late for " +
             std::to_string(frequency_ * n) + " hours. ";
    }
    throw std::runtime_error(
        "Notification argument is invalid for Notify Late Events!");
  }

private:
  int frequency_;
};

class CustomNotifyLateEvent final : public NotifyLateEvent {
public:
  CustomNotifyLateEvent(const std::string &name, int deadline, int frequency,
                        std::string (*generator)(int))
      : NotifyLateEvent(name, deadline, frequency), generator_(generator) {}

  std::string GetNotification(int n) const override {
    // Must call base class implementation, then append generator output
    std::string base = NotifyLateEvent::GetNotification(n);
    std::string extra = generator_ ? generator_(n) : std::string();
    return base + extra;
  }

private:
  std::string (*generator_)(int);
};

class Memo {
public:
  Memo() = delete;

  // Simulate hours 1..duration
  explicit Memo(int duration) : duration_(duration), current_hour_(0) {
    events_.clear();
  }

  ~Memo() = default;

  void AddEvent(const Event *event) { events_.push_back(event); }

  void Tick() {
    if (duration_ <= 0) return;
    if (current_hour_ >= duration_) {
      // still advance but nothing scheduled beyond duration spec
      ++current_hour_;
      return;
    }
    ++current_hour_;

    for (const Event *ev : events_) {
      if (ev == nullptr) continue;
      if (ev->IsComplete()) continue;

      const int deadline = ev->GetDeadline();
      // NotifyBeforeEvent check first to handle its two-phase reminders
      if (auto nb = dynamic_cast<const NotifyBeforeEvent *>(ev)) {
        int pre_time = deadline - nb->GetNotifyTime() + 1; // matches sample
        if (current_hour_ == pre_time) {
          std::cout << nb->GetNotification(0) << std::endl;
        }
        if (current_hour_ == deadline) {
          std::cout << nb->GetNotification(1) << std::endl;
        }
        continue;
      }

      // NotifyLateEvent (also covers CustomNotifyLateEvent)
      if (auto nl = dynamic_cast<const NotifyLateEvent *>(ev)) {
        if (current_hour_ == deadline) {
          std::cout << nl->GetNotification(0) << std::endl;
        } else if (current_hour_ > deadline && nl->GetFrequency() > 0) {
          int diff = current_hour_ - deadline;
          if (diff % nl->GetFrequency() == 0) {
            int n = diff / nl->GetFrequency();
            if (n > 0) {
              std::cout << nl->GetNotification(n) << std::endl;
            }
          }
        }
        continue;
      }

      // NormalEvent
      if (auto nm = dynamic_cast<const NormalEvent *>(ev)) {
        if (current_hour_ == deadline) {
          std::cout << nm->GetNotification(0) << std::endl;
        }
        continue;
      }
    }
  }

private:
  int duration_;
  int current_hour_;
  std::vector<const Event *> events_;
};

#endif // SRC_HPP

