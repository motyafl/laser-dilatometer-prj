#pragma once
#include "duckdb/duckdb.hpp"
#include "protocol.hpp"
#include <thread>
#include <string>
#include <iostream>

using namespace duckdb;

class DatabaseHandler {
private:
    DuckDB db;
    double last_id;
public:
    DatabaseHandler(std::string db_path) : db(db_path), last_id(0) {
        Connection con(db);
        con.Query("DROP TABLE IF EXISTS Telemetry");
        auto res = con.Query("CREATE TABLE Telemetry (r_T DOUBLE, pressure DOUBLE, temp DOUBLE, phase_diff DOUBLE, alpha DOUBLE)");
        if (res->HasError()) {
            std::cerr << "Failed to create table: " << res->GetError() << std::endl;
        }
    }

    // --- DEEP RESET METHOD ---
    void reset() {
        Connection con(db);
        con.Query("DROP TABLE IF EXISTS Telemetry");
        con.Query("CREATE TABLE Telemetry (r_T DOUBLE, pressure DOUBLE, temp DOUBLE, phase_diff DOUBLE, alpha DOUBLE)");
        last_id = 0;
        std::cout << "[SYSTEM] Database Table Deleted and Recreated." << std::endl;
    }

    void write_Telemetry(const Telemetry& data) {
        Connection w_con(db);
        Appender appender(w_con, "Telemetry");
        appender.BeginRow();
        appender.Append<double>(data.real_time);
        appender.Append<double>(data.pressure);
        appender.Append<double>(data.temperature);
        appender.Append<double>(data.phase_diff);
        appender.Append<double>(data.alpha);
        appender.EndRow();
        appender.Flush();
    }

    std::string read_Telemetry() {
        Connection r_con(db);
        auto result = r_con.Query("SELECT r_T, pressure, temp, phase_diff, alpha FROM Telemetry WHERE r_T > " + std::to_string(last_id));
        std::string logs = "";
        
        for (auto& row : *result) {
            double r_T = row.GetValue<double>(0);
            double p = row.GetValue<double>(1);
            double t = row.GetValue<double>(2);
            double phi = row.GetValue<double>(3);
            double a = row.GetValue<double>(4);
            this->last_id = r_T;
            
            char buf[256];
            snprintf(buf, sizeof(buf), "[DB] r_T: %.1fm | p: %.2ePa | T: %.1fK | phi: %.4f | alpha: %.4e\n", r_T/60.0, p, t, phi, a);
            logs += buf;
        }
        return logs;
    }
};