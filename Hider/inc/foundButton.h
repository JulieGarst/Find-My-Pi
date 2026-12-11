#pragma once
#include <linux/gpio.h>
#include <atomic>

class foundButton {
public:
  explicit foundButton();
  ~foundButton();
  
  void waitforButtonPressed();

  std::atomic<bool> pressed;

private:
  struct gpioevent_request req; // Struct to request event-based GPIO lines
  int fd = -1;

};
