#pragma once
#include "protocol.hpp"
#include <thread>
#include <chrono>
#include <atomic>
#include <cmath>
#include <iostream>
#include <algorithm>

using namespace std;

class Stand {
private:
    Telemetry tel;
    
    // True physical state flags
    atomic<bool> is_running{true};
    atomic<bool> vacuum_pumping{false};
    atomic<bool> furnace_on{false};
    atomic<bool> is_measuring{false}; 
    atomic<bool> vent_requested{false};

    thread clock_thread, vacuum_thread, furnace_thread, laser_thread;

public:
    Stand() : tel{} {}
    
    Telemetry& get_telemetry() { return tel; }
    
    bool isSystemRunning() const { return is_running; }
    bool isVacuumPumping() const { return vacuum_pumping; }
    bool isVacuumAchieved() const { return tel.v_flag; }
    bool isFurnaceOn() const { return furnace_on; }
    bool isMeasuring() const { return is_measuring; }

    void setTimeMult(double mult) { tel.time_mult = mult; }
    void setSampleLength(double len) { tel.s_length = len; }

    void emergencyStop() {
        is_running = false;
        furnace_on = false;
        vacuum_pumping = false;
        is_measuring = false;
        cout << "[SYSTEM] EMERGENCY STOP TRIGGERED!" << endl;
    }

    void requestVent() {
        vent_requested = true;
    }

    // --- DEEP RESET METHOD ---
    void reset() {
        // 1. Halt all active loops safely
        is_running = false;
        furnace_on = false;
        vacuum_pumping = false;
        is_measuring = false;
        vent_requested = false;
        
        // 2. Give detached threads a fraction of a second to notice the flags and exit their loops
        this_thread::sleep_for(chrono::milliseconds(200)); 
        
        // 3. Recreate/Reset the Telemetry instance to default values
        tel = Telemetry{}; 
        
        // 4. Re-enable the system for the next run
        is_running = true; 
        cout << "[SYSTEM] Stand and Telemetry Reset Complete." << endl;
    }

    // --- UNIFIED HEATING THREAD ---
    void heating_cycle(double t_speed_pre, double t_speed_mes) {
        // 1. Wait for vacuum
        while (is_running && !tel.v_flag) { this_thread::sleep_for(chrono::milliseconds(100)); }
        
        // Main loop to allow multiple measurement runs
        while (is_running && furnace_on) {
            
            // Ensure we are exactly at 1300K before starting a run
            if (tel.temperature < 1300.0) {
                while (is_running && furnace_on && tel.temperature < 1300.0) {
                    tel.temperature += t_speed_pre * tel.time_mult / 60.0;
                    this_thread::sleep_for(chrono::seconds(1));
                }
            } else if (tel.temperature > 1300.0) {
                // Cool down to 1300K with ANTI-OVERSHOOT logic
                while (is_running && furnace_on && tel.temperature > 1300.0) {
                    double step = 5.0 * tel.time_mult;
                    if (tel.temperature - step <= 1300.0) {
                        tel.temperature = 1300.0;
                    } else {
                        tel.temperature -= step;
                    }
                    this_thread::sleep_for(chrono::seconds(1));
                }
            }

            // 2. WAIT FOR USER INPUT to start measurement
            while (is_running && furnace_on && !tel.mes_flag) {
                this_thread::sleep_for(chrono::milliseconds(100));
            }

            // 3. Measurement Phase (1300K to 2000K)
            is_measuring = true; 
            while (is_running && furnace_on && tel.temperature < 2000.0) {
                tel.temperature += t_speed_mes * tel.time_mult; 
                this_thread::sleep_for(chrono::seconds(1));
            }
            
            // Measurement complete
            is_measuring = false;
            tel.mes_flag = false; // Reset flag so user can trigger another run later
        }
        
        // 4. ACTIVE COOLING (Triggered when user clicks STOP FURNACE)
        while (is_running && !furnace_on && tel.temperature > 300.0) {
            double step = 5.0 * tel.time_mult;
            if (tel.temperature - step <= 300.0) {
                tel.temperature = 300.0;
            } else {
                tel.temperature -= step;
            }
            this_thread::sleep_for(chrono::seconds(1));
        }
    }

    // --- VACUUM THREAD ---
    void vacuum_cycle() {
        vacuum_pumping = true;
        double p_fin = 1e-5, p_speed = 50, p_init = 1e5, volume = 20, C = 0.0256;
        double speed_eff = (p_speed * C) / (p_speed + C);
        tel.pressure = p_init;

        while (is_running && !vent_requested && tel.pressure > p_fin) {
            tel.pressure = p_init * exp(-(speed_eff / volume) * tel.real_time);
            this_thread::sleep_for(chrono::seconds(1));
        }
        tel.v_flag = true;
        
        while (is_running && !vent_requested) { this_thread::sleep_for(chrono::milliseconds(100)); }
        
        while (is_running && tel.pressure < p_init) {
            tel.pressure += 5000.0; 
            this_thread::sleep_for(chrono::milliseconds(100));
        }
        tel.pressure = p_init;
        tel.v_flag = false;
        vacuum_pumping = false;
    }

    // --- LASER THREAD ---
    void laser_cycle() {
        double lambda = 652e-9; 
        
        while (is_running && (!tel.mes_flag || tel.temperature < 1300.0)) { 
            this_thread::sleep_for(chrono::milliseconds(100)); 
        }

        double T_low = tel.temperature;
        if (T_low < 1300.0) T_low = 1300.0;

        while (is_running && tel.temperature < 2000.0) {
            double T_high = tel.temperature;
            if (T_high - T_low >= 100.0) {
                double delta_T = T_high - T_low;
                double sim_temp = (T_low + T_high) / 2.0;
                
                // STRICT PAPER EQUATION (3) for Glassy Carbon
                double alpha_1e6 = 110.69 
                                 - 0.26448 * sim_temp 
                                 + 2.4677e-4 * sim_temp * sim_temp 
                                 - 1.0196e-7 * sim_temp * sim_temp * sim_temp 
                                 + 1.584e-11 * sim_temp * sim_temp * sim_temp * sim_temp;

                double alpha_true = alpha_1e6 * 1e-6;
                double delta_L = tel.s_length * alpha_true * delta_T;
                tel.phase_diff = (4.0 * 3.14159265358979 * delta_L) / lambda;

                // Store Alpha for GUI/DB (Already multiplied by 10^6)
                tel.alpha = alpha_1e6; 
                
                T_low = T_high;
            }
            this_thread::sleep_for(chrono::seconds(1));
        }
    }

    // --- CONTROL METHODS ---
    void startClock() {
        if (clock_thread.joinable()) clock_thread.join();
        clock_thread = thread(&Stand::clocks, this);
        clock_thread.detach();
    }
    void clocks() {
        int tick = 0;
        while (is_running) { tel.real_time = tick * tel.time_mult; tick++; this_thread::sleep_for(chrono::seconds(1)); }
    }

    void startVacuum() {
        if (vacuum_pumping) return;
        vent_requested = false;
        if (vacuum_thread.joinable()) vacuum_thread.join();
        vacuum_thread = thread(&Stand::vacuum_cycle, this);
        vacuum_thread.detach();
    }

    void startFurnace(double speed) {
        if (furnace_on) return;
        furnace_on = true;
        if (furnace_thread.joinable()) furnace_thread.join();
        furnace_thread = thread(&Stand::heating_cycle, this, speed, 0.067); 
        furnace_thread.detach();
    }

    void stopFurnace() {
        furnace_on = false;
    }

    void startMeasurement() {
        tel.mes_flag = true;
        if (laser_thread.joinable()) laser_thread.join();
        laser_thread = thread(&Stand::laser_cycle, this);
        laser_thread.detach();
    }
};