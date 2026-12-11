#include "../inc/foundButton.h"

#include <poll.h>                                                     // poll() defined here
#include <sys/ioctl.h>                                                // ioctl() defined here
#include <string.h>                                                   // memset() and strlen() defined here
#include <fcntl.h>                                                    // open() and O_RDONLY defined here
#include <unistd.h>                                                   // close() defined here
#include <iostream> 
#include <cerrno>
#include <stdexcept>                                                   // Til fejlhåndtering
#include <cstdio>
#define FOUND_BTN 5                                                    // Define GPIO line
#define POLL_TIMEOUT_MS 0

foundButton::foundButton() {
    pressed = false;

    fd = open("/dev/gpiochip0", O_RDONLY);                           // Open gpiochip0 as read-only devices
    if (fd < 0)  { throw std::runtime_error("open() fejlede"); }
    memset(&req, 0, sizeof(req));                                    // Populate gpioevent_request struct with 0s to be safe
    req.lineoffset = FOUND_BTN;                                      // Specify GPIO line we want to access
    req.eventflags = GPIOEVENT_REQUEST_FALLING_EDGE;                 // Set GPIO line to report falling edge
    
    req.handleflags = GPIOHANDLE_REQUEST_INPUT;                      // Set GPIO line as input
    strcpy(req.consumer_label, "Found button monitor");              // Set a name to be shown when gpioinfo is called

    int ret_val = ioctl(fd, GPIO_GET_LINEEVENT_IOCTL, &req);
    if (ret_val < 0) {
      perror("ioctl()");
      close(fd);
      throw std::runtime_error("open() fejlede");
    }
}

foundButton::~foundButton() {
    close(req.fd);
    close(fd);
}
  
void foundButton::waitforButtonPressed() 
{
    // Struct holding file descriptors to poll
    struct pollfd fds;
    // Struct to store GPIO event data
    struct gpioevent_data data;

    pressed = false;

    fds.fd = req.fd;                                                   // Copy file descriptor to fd in struct pollfd
    fds.events = POLLIN;                                               // Event to monitor: data available to read
    fds.revents = 0;                                                   // Reset revents before monitoring GPIO line

    // tøm evt gamle event i køen 
    while (true)
    {
    fds.revents = 0;
    int ready = poll(&fds, 1, 0);                                       // 0 = vent ikke

    if (ready <= 0 || !(fds.revents & POLLIN))
        break;

    if (read(fds.fd, &data, sizeof(data)) != sizeof(data))
        break;
    }

    std::cout << "Monitoring found button for falling edge...\n";


    // Read events on GPIO line infinitely
  while (true) {
      int ret_val = poll(&fds, 1, -1);                                     // Use poll() to monitor the file descriptor

      if (ret_val < 0) {
          if (errno == EINTR) continue;                                    // kræver #include <cerrno>
          perror("poll()");
          return;                                                          // eller throw
      }
  
      if (fds.revents & POLLIN) {                                           // Check if data is available
        ssize_t bytes = read(fds.fd, &data, sizeof(data));
        if (bytes != sizeof(data)) { perror("read"); }                      // Handle error
        else if (data.id == GPIOEVENT_EVENT_FALLING_EDGE) {                 //Falling edge
                std::cout << "Fundet button pressed\n";
                static uint64_t lastPress = 0;
                constexpr uint64_t debounceNs = 200000000;                  // 200 ms

                if (lastPress != 0 && data.timestamp - lastPress < debounceNs) {
                    continue;
                }
                lastPress = data.timestamp;
                pressed = true;
                return;                                                      // ud af funktionen
            } 
       }                                                                     // End of if (fds[i].revents & POLLIN)
  }                                                                          // End of while loop
}