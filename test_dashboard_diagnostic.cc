#include <iostream>
#include <memory>
#include <mujoco/mujoco.h>
#include "mjpc/tasks/simple_car/simple_car.h"
#include "mjpc/dashboard_data.h"
#include "mjpc/dashboard_render.h"

int main() {
  std::cout << "🔍 Dashboard Diagnostic Tool" << std::endl;
  std::cout << "=============================" << std::endl << std::endl;

  // 1. Load task
  std::cout << "1️⃣  Loading Simple Car task..." << std::endl;
  auto task = std::make_unique<mjpc::SimpleCar>();
  std::cout << "   ✓ Task name: " << task->Name() << std::endl;
  std::cout << "   ✓ XML path: " << task->XmlPath() << std::endl << std::endl;

  // 2. Load model
  std::cout << "2️⃣  Loading model..." << std::endl;
  char error[1000] = "";
  std::string xml_path = "build/mjpc/tasks/" + task->XmlPath();
  mjModel* model = mj_loadXML(xml_path.c_str(), nullptr, error, 1000);

  if (!model) {
    std::cerr << "   ✗ Error loading model: " << error << std::endl;
    return 1;
  }
  std::cout << "   ✓ Model loaded successfully" << std::endl;
  std::cout << "   - Actuators: " << model->nu << std::endl;
  std::cout << "   - DOFs: " << model->nv << std::endl;
  std::cout << "   - Positions: " << model->nq << std::endl << std::endl;

  // 3. Create data
  std::cout << "3️⃣  Creating simulation data..." << std::endl;
  mjData* data = mj_makeData(model);
  std::cout << "   ✓ Data created" << std::endl << std::endl;

  // 4. Create dashboard objects
  std::cout << "4️⃣  Initializing dashboard..." << std::endl;
  mjpc::DashboardDataExtractor dashboard_extractor(model);
  mjpc::DashboardRenderer dashboard_renderer(1920, 1080);
  std::cout << "   ✓ Dashboard initialized" << std::endl << std::endl;

  // 5. Run simulation with diagnostics
  std::cout << "5️⃣  Running simulation (100 steps)..." << std::endl;
  std::cout << "=============================" << std::endl << std::endl;

  mj_resetData(model, data);

  for (int step = 0; step < 100; step++) {
    // Apply control input to make car move
    if (step < 50) {
      data->ctrl[0] = 1.0;  // Forward acceleration
    } else {
      data->ctrl[0] = -0.5; // Deceleration
    }

    // Step simulation
    mj_step(model, data);

    // Extract dashboard data
    mjpc::DashboardData dashboard_data;
    dashboard_extractor.update(data, dashboard_data);

    // Render dashboard (will print to console)
    dashboard_renderer.render(dashboard_data);

    // Print diagnostic info every 10 steps
    if (step % 10 == 0) {
      printf("\n📊 DIAGNOSTIC [Step %3d]:\n", step);
      printf("   Position:    x=%.3f, y=%.3f, z=%.3f\n",
             dashboard_data.position_x, dashboard_data.position_y, dashboard_data.position_z);
      printf("   Velocity:    vx=%.3f, vy=%.3f, vz=%.3f\n",
             dashboard_data.velocity_x, dashboard_data.velocity_y, dashboard_data.velocity_z);
      printf("   Speed:       %.3f m/s (%.1f km/h)\n",
             dashboard_data.speed, dashboard_data.speed_kmh);
      printf("   RPM:         %.0f\n", dashboard_data.rpm);
      printf("   Fuel:        %.1f%%\n", dashboard_data.fuel);
      printf("   Temp:        %.1f°C\n", dashboard_data.temperature);
      printf("   ✓ Data extraction working!\n");
    }
  }

  std::cout << "\n=============================" << std::endl;
  std::cout << "✅ Simulation completed successfully!" << std::endl << std::endl;

  // 6. Analysis
  std::cout << "📋 Analysis:" << std::endl;
  std::cout << "=============================" << std::endl;

  // Final check
  mjpc::DashboardData final_data;
  dashboard_extractor.update(data, final_data);

  if (final_data.speed_kmh > 0) {
    std::cout << "✅ Data extraction: WORKING" << std::endl;
    std::cout << "   └─ Speed changes from 0 to " << final_data.speed_kmh << " km/h" << std::endl;
  } else {
    std::cout << "⚠️  Data extraction: POSSIBLY BROKEN" << std::endl;
    std::cout << "   └─ Speed did not change (remained at 0 km/h)" << std::endl;
  }

  std::cout << std::endl;
  std::cout << "🔍 Possible Issues:" << std::endl;
  if (final_data.speed_kmh > 0) {
    std::cout << "✓ Needle should be moving" << std::endl;
    std::cout << "✓ Check if OpenGL is enabled (#ifdef MJPC_ENABLE_OPENGL)" << std::endl;
    std::cout << "✓ Check if render() is called in main loop" << std::endl;
  } else {
    std::cout << "✗ Speed is 0 - needle cannot move without speed" << std::endl;
    std::cout << "✗ Check if control input is applied correctly" << std::endl;
    std::cout << "✗ Check if model joints are correctly defined" << std::endl;
  }

  std::cout << std::endl;

  // Cleanup
  mj_deleteData(data);
  mj_deleteModel(model);

  return 0;
}
