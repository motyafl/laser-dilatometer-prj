#pragma once
#include <iostream>

struct Telemetry {
    double temperature = 300.0;
    double pressure = 1e5;
    double s_length = 0.006;      // Default 6mm as per paper
    double phase_diff = 0.0;      // Analogue difference (radians)
    double alpha = 0.0;           // Calculated Thermal Expansion Coefficient (K^-1)
    double real_time = 0.0;
    
    bool v_flag = false;          // Vacuum achieved
    bool mes_flag = false;        // Measurement armed
    double time_mult = 600.0;       // Simulation speed multiplier
};
