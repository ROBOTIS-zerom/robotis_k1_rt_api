#pragma once

#include "humanoid_rt_api/common/rt_atomic_buffer.hpp"

// Hardware and robot specifications (example)
constexpr size_t JOINT_COUNT = 23; // e.g., 23 joints

namespace humanoid_rt_api {

// -------------------------------------------------------------------
// 1. Individual Data Structure Definitions
//    (Data filled or read by each module)
// -------------------------------------------------------------------

// Core 2 (I/O) -> Core 4 (EKF)
struct MCUSensorData {
    // To avoid data copy overhead in the 1kHz loop,
    // we use C-style arrays and POD (Plain Old Data) types as much as possible.
    double joint_positions[JOINT_COUNT];
    double joint_velocities[JOINT_COUNT];
    double ft_sensor_data[6];
};

// Core 4 (IMU) -> Core 4 (EKF)
struct IMUData {
    double orientation[4];       // w, x, y, z
    double angular_velocity[3];  // x, y, z
    double linear_acceleration[3];// x, y, z
};

// Core 4 (EKF) -> Core 1 (WBC), Core 3 (AI)
struct EstimatedState {
    double base_position[3];
    double base_orientation[4];
    double base_linear_velocity[3];
    double base_angular_velocity[3];
    
    // Final joint state after EKF fuses MCU/IMU data
    double joint_positions[JOINT_COUNT];
    double joint_velocities[JOINT_COUNT];
};

// Core 3 (AI) -> Core 1 (WBC)
struct AIPolicyTarget {
    double target_base_velocity[3]; // e.g., RL policy outputs target velocity
    double target_foot_placement[6]; // Target foot placement for both feet
};

// Core 1 (WBC) -> Core 2 (I/O)
struct WBCCommand {
    double joint_torques[JOINT_COUNT];
    double joint_k_p[JOINT_COUNT];
    double joint_k_d[JOINT_COUNT];
};


// -------------------------------------------------------------------
// 2. ⭐️ Central Shared Data Structure
//    (Accessed by all RT threads)
// -------------------------------------------------------------------
// This struct will be created by the main node (A55) and
// passed as a std::shared_ptr to all real-time threads (A76 Cores 1-4).
// -------------------------------------------------------------------
struct RTSharedData {
    
    // Written by Core 2 (I/O), Read by Core 4 (EKF)
    common::RtAtomicBuffer<MCUSensorData> mcu_sensor_data;

    // Written by Core 4 (IMU Parser), Read by Core 4 (EKF)
    common::RtAtomicBuffer<IMUData> imu_data;

    // Written by Core 4 (EKF), Read by Core 1 (WBC) and Core 3 (AI)
    common::RtAtomicBuffer<EstimatedState> estimated_state;

    // Written by Core 3 (AI), Read by Core 1 (WBC)
    common::RtAtomicBuffer<AIPolicyTarget> ai_policy_target;

    // Written by Core 1 (WBC), Read by Core 2 (I/O)
    common::RtAtomicBuffer<WBCCommand> wbc_command;
};

}  // namespace humanoid_rt_api