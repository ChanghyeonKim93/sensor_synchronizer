/*
    F446_SYNC_AND_TRIGGER
        Designed by Changhyeon Kim, 2025.09.
        e-mail: hyun91015 at gmail.com
*/

#include <chrono>
#include <string>
#include "mbed.h"

Timer timer;

// USB Serial Port
#define USB_SERIAL_BAUDRATE 460800
#define USB_SERIAL_TX USBTX
#define USB_SERIAL_RX USBRX

// Trigger Digital Signal
#define TRIGGER_PERIOD_US 50000 // 20 Hz
#define TRIGGER_LOW_US 2000     // 2 ms
DigitalOut trigger_signal(PC_8);

Timeout trigger_timeout;
void SetTriggerHigh() { trigger_signal = 1; }

// GPRMC Serial Port
#define GPRMC_PERIOD_US 1'000'000 // 1 sec
#define GPRMC_SERIAL_BAUDRATE 9600
#define GPRMC_SERIAL_TX PC_10
#define GPRMC_SERIAL_RX PC_11
BufferedSerial sync_serial(GPRMC_SERIAL_TX, GPRMC_SERIAL_RX,
                           GPRMC_SERIAL_BAUDRATE);
// Sample nmea_msg:
// "$GPRMC,000000.000,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*00\r\n"
void SendFakeGPRMC()
{
  std::chrono::microseconds trigger_time = timer.elapsed_time();
  const uint32_t sec = trigger_time.count() / 1'000'000;
  const uint32_t hour = (sec / 3600) % 24;
  const uint32_t min = (sec / 60) % 60;
  const uint32_t s = sec % 60;
  const uint32_t ms = sec / 1000;
  const uint32_t ms3 = ms % 1000; // 소수점 3자리

  char buf[128];
  sprintf(buf, "$GPRMC,%02d%02d%02d.%03d,A,2,N,1,E,,,230394,0,W,A", hour, min,
          s, ms3);
  sync_serial.write(buf, strlen(buf));
}

int main()
{
  timer.start();
  std::chrono::microseconds last_trigger_time = timer.elapsed_time();
  std::chrono::microseconds last_gprmc_time = timer.elapsed_time();

  while (true)
  {
    auto now = timer.elapsed_time();

    if ((now - last_trigger_time).count() >= TRIGGER_PERIOD_US)
    {
      trigger_signal = 0;
      last_trigger_time = now;
      trigger_timeout.attach(&SetTriggerHigh,
                             std::chrono::microseconds(TRIGGER_LOW_US));
    }
    if ((now - last_gprmc_time).count() >= GPRMC_PERIOD_US)
    {
      SendFakeGPRMC();
      last_gprmc_time = now;
    }
  }
}
