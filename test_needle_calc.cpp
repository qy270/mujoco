#include <cmath>
#include <cstdio>

int main() {
  // Test speedometer needle calculation
  float start_angle = M_PI * 1.1667f;  // 210°
  float end_angle = M_PI * -0.1667f;   // -30°
  const int MAX_SPEED = 10;
  
  printf("Speedometer test (0-10 km/h):\n");
  printf("start_angle = %.4f rad (%.1f°)\n", start_angle, start_angle * 180 / M_PI);
  printf("end_angle = %.4f rad (%.1f°)\n", end_angle, end_angle * 180 / M_PI);
  
  for (double speed = 0; speed <= 10; speed += 2.5) {
    double speed_clamped = (speed > (double)MAX_SPEED) ? (double)MAX_SPEED : speed;
    float needle_angle = start_angle - (start_angle - end_angle) * speed_clamped / (float)MAX_SPEED;
    float nx = cos(needle_angle);
    float ny = sin(needle_angle);
    printf("Speed %.1f km/h: angle=%.4f rad (%.1f°), nx=%.3f, ny=%.3f\n", 
           speed, needle_angle, needle_angle * 180 / M_PI, nx, ny);
  }
  
  printf("\nTachometer test (0-500 RPM):\n");
  const int MAX_RPM = 500;
  for (double rpm = 0; rpm <= 500; rpm += 125) {
    double rpm_clamped = (rpm > (double)MAX_RPM) ? (double)MAX_RPM : rpm;
    float needle_angle = start_angle - (start_angle - end_angle) * rpm_clamped / (float)MAX_RPM;
    float nx = cos(needle_angle);
    float ny = sin(needle_angle);
    printf("RPM %.0f: angle=%.4f rad (%.1f°), nx=%.3f, ny=%.3f\n", 
           rpm, needle_angle, needle_angle * 180 / M_PI, nx, ny);
  }
  
  return 0;
}
