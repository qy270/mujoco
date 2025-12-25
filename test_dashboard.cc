// Simple test program for dashboard data extraction
#include <mujoco/mujoco.h>
#include "mjpc/dashboard_data.h"
#include "mjpc/utilities.h"

int main() {
  // Load SimpleCar model
  std::string model_path = mjpc::GetModelPath("simple_car/task.xml");
  char error[1000] = "Could not load model";
  mjModel* m = mj_loadXML(model_path.c_str(), nullptr, error, 1000);

  if (!m) {
    fprintf(stderr, "Error loading model: %s\n", error);
    return 1;
  }

  fprintf(stderr, "Model loaded successfully!\n");

  // Create data
  mjData* d = mj_makeData(m);

  // Create dashboard data extractor
  mjpc::DashboardDataExtractor extractor(m);
  mjpc::DashboardData dashboard;

  fprintf(stderr, "\nRunning simulation for 5 seconds...\n\n");

  // Run simulation for 100 steps (0.2 seconds)
  for (int i = 0; i < 100; i++) {
    mj_step(m, d);

    // Print data every 50 steps
    if (i % 50 == 0) {
      extractor.update(d, dashboard);
      fprintf(stderr, "Step %d (time=%.3f s):\n", i, d->time);
      extractor.print(dashboard);
    }
  }

  // Cleanup
  mj_deleteData(d);
  mj_deleteModel(m);

  fprintf(stderr, "Test completed successfully!\n");
  return 0;
}
