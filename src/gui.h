#pragma once
#include "imgui.h"
#include "protocol.hpp"
#include <vector>
#include <cmath>
#include <string>
#include <cstdio>
#include <chrono>
#include "gen.hpp"
#include "Ddb.hpp"

inline void MyStyleSelector(const char* label) {
    static int style_idx = 0;
    if (ImGui::Combo(label, &style_idx, "Dark\0Light\0Classic\0")) {
        if (style_idx == 0) ImGui::StyleColorsDark();
        if (style_idx == 1) ImGui::StyleColorsLight();
        if (style_idx == 2) ImGui::StyleColorsClassic();
    }
}

struct ExampleAppLog {
    ImGuiTextBuffer Buf;
    ImGuiTextFilter Filter;
    ImVector<int>   LineOffsets;
    bool            AutoScroll;
    ExampleAppLog() { AutoScroll = true; Clear(); }
    void Clear() { Buf.clear(); LineOffsets.clear(); LineOffsets.push_back(0); }
    void AddLog(const char* fmt, ...) IM_FMTARGS(2) {
        int old_size = Buf.size();
        va_list args;
        va_start(args, fmt);
        Buf.appendfv(fmt, args);
        va_end(args);
        for (int new_size = Buf.size(); old_size < new_size; old_size++)
            if (Buf[old_size] == '\n') LineOffsets.push_back(old_size + 1);
    }

    void Draw(const char* title, bool* p_open = NULL) {
        if (!ImGui::Begin(title, p_open)) { ImGui::End(); return; }
        if (ImGui::Button("Clear ")) Clear();
        ImGui::SameLine();
        Filter.Draw("Filter ", -100.0f);
        ImGui::Separator();
        if (ImGui::BeginChild("scrolling ", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar)) {
            if (Filter.IsActive()) {
                const char* buf_begin = Buf.begin();
                const char* line = buf_begin;
                for (int line_no = 0; line != NULL; line_no++) {
                    const char* line_end = (line_no + 1 < LineOffsets.Size) ? (buf_begin + LineOffsets[line_no + 1] - 1) : NULL;
                    if (Filter.PassFilter(line, line_end)) ImGui::TextUnformatted(line, line_end);
                    line = line_end && line_end[1] ? line_end + 1 : NULL;
                }
            } else {
                ImGui::TextUnformatted(Buf.begin());
            }
            if (AutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1.0f);
        }
        ImGui::EndChild();
        ImGui::End();
    }
};

void DrawDilatometerSchematic(ImVec2 pos, bool vac_on, bool heat_on, bool mes_on) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    float S = 1.8f;
    auto P = [&](float x, float y) { return ImVec2(pos.x + x * S, pos.y + y * S); };
    ImU32 c_case     = IM_COL32(220, 220, 220, 255);
    ImU32 c_graphite = IM_COL32(60, 60, 70, 255);     
    ImU32 c_mirror   = IM_COL32(180, 210, 240, 255); 
    ImU32 c_sample   = heat_on ? IM_COL32(255, 100, 50, 255) : IM_COL32(180, 70, 70, 255);
    ImU32 c_laser    = IM_COL32(255, 0, 0, 230);     
    ImU32 c_coil     = heat_on ? IM_COL32(255, 140, 20, 255) : IM_COL32(50, 80, 180, 255);
    ImU32 c_glow     = heat_on ? IM_COL32(255, 100, 0, 40) : IM_COL32(0,0,0,0);
    ImU32 c_optics   = IM_COL32(100, 200, 255, 150); 

    draw->AddRect(P(20, 0), P(380, 70), c_case, 4.0f);
    draw->AddText(P(30, 10), c_case, "Optic Unit ");

    draw->AddRectFilled(P(40, 30), P(80, 60), IM_COL32(80,80,80,255)); 
    draw->AddText(P(42, 35), IM_COL32(255,255,255,200), "LASER ");
    draw->AddRectFilled(P(320, 30), P(360, 60), IM_COL32(50,150,50,255)); 
    draw->AddText(P(325, 35), IM_COL32(255,255,255,200), "SENS ");

    draw->AddLine(P(160, 30), P(170, 40), c_optics, 3.0f);
    draw->AddLine(P(230, 30), P(240, 40), c_optics, 3.0f);

    for(int i=0; i < 3; i++) {
        float cy = 300.0f + (i * 50.0f);
        draw->AddCircleFilled(P(90, cy), 12.0f * S, c_coil); 
        draw->AddCircleFilled(P(90, cy), 6.0f * S, IM_COL32(30,30,30,255)); 
        draw->AddCircleFilled(P(310, cy), 12.0f * S, c_coil); 
        draw->AddCircleFilled(P(310, cy), 6.0f * S, IM_COL32(30,30,30,255)); 
    }
    if (heat_on) draw->AddRectFilled(P(100, 250), P(300, 450), c_glow, 20.0f);

    float stand_level = 380.0f; 
    float cell_bot = 480.0f;
    float cell_top = 250.0f;

    draw->AddRectFilled(P(120, stand_level), P(280, cell_bot), c_graphite);
    draw->AddRectFilled(P(120, cell_top), P(135, stand_level), c_graphite); 
    draw->AddRectFilled(P(265, cell_top), P(280, stand_level), c_graphite); 

    for(int i=0; i < 3; i++) {
        float step_h = 20.0f, step_w = 15.0f;
        draw->AddRectFilled(P(120 - (i*step_w), cell_top - ((i+1)*step_h)), 
                            P(135, cell_top - (i*step_h)), c_graphite); 
        draw->AddRectFilled(P(265, cell_top - ((i+1)*step_h)), 
                            P(280 + (i*step_w), cell_top - (i*step_h)), c_graphite);
    }

    ImVec2 wedge[] = { P(195, cell_top - 60), P(205, cell_top - 60), P(202, stand_level), P(198, stand_level) };
    draw->AddConvexPolyFilled(wedge, 4, c_graphite);

    float illum_top = 320.0f;
    float illum_bot = stand_level; 

    draw->AddRectFilled(P(122, illum_top), P(132, illum_bot), IM_COL32(180,180,180,255)); 
    draw->AddRectFilled(P(124, illum_top+2), P(130, illum_bot-2), heat_on ? IM_COL32(255,255,200,255) : IM_COL32(120,120,120,255));
    draw->AddRectFilled(P(268, illum_top), P(278, illum_bot), IM_COL32(180,180,180,255));
    draw->AddRectFilled(P(270, illum_top+2), P(276, illum_bot-2), heat_on ? IM_COL32(255,255,200,255) : IM_COL32(120,120,120,255));

    draw->AddRectFilled(P(145, stand_level), P(185, stand_level+5), c_mirror); 
    draw->AddText(P(150, 400), IM_COL32(200,200,200,200), "Mirror ");

    float sample_top = 330.0f;
    draw->AddRectFilled(P(215, sample_top), P(255, stand_level), c_sample);
    draw->AddRect(P(215, sample_top), P(255, stand_level), IM_COL32(0,0,0,255));
    draw->AddText(P(218, 340), IM_COL32(200,200,200,200), "Sample ");

    if (mes_on) {
        draw->AddLine(P(80, 35), P(235, 35), c_laser, 2.0f); 
        draw->AddLine(P(165, 35), P(165, stand_level), c_laser, 1.5f); 
        draw->AddLine(P(165, stand_level), P(165, 35), c_laser, 1.5f); 
        draw->AddLine(P(235, 35), P(235, sample_top), c_laser, 1.5f); 
        draw->AddLine(P(235, sample_top), P(235, 35), c_laser, 1.5f); 
        draw->AddLine(P(235, 35), P(320, 35), c_laser, 2.0f);
    }

    if (!vac_on) {
        draw->AddText(P(190, 150), IM_COL32(100,100,100,255), "AIR ");
        for (float gy = 70.0f; gy < 340.0f; gy += 25.0f) {
            for (float gx = 150.0f; gx < 270.0f; gx += 25.0f) {
                draw->AddCircleFilled(P(gx, gy), 2.0f, IM_COL32(100,100,100,100));
            }
        }
    } else {
        draw->AddText(P(175, 150), IM_COL32(50,200,50,200), "VACUUM ");
    }
}

void RenderControlPanel(Stand* test, DatabaseHandler* db, Telemetry* t, ExampleAppLog* log) {
    ImGui::Begin("Operation Control");
    
    // 1. EMERGENCY STOP
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.0f, 0.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1.0f, 0.0f, 0.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.6f, 0.0f, 0.0f, 1.0f));
    if (ImGui::Button("EMERGENCY STOP ", ImVec2(-1, 50))) {
        test->emergencyStop();
        log->AddLog("[EMERGENCY] ALL SYSTEMS HALTED!\n ");
    }
    ImGui::PopStyleColor(3);
    ImGui::Dummy(ImVec2(0, 5));

    // 2. SYSTEM RESET
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.8f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.7f, 0.9f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.1f, 0.5f, 0.7f, 1.0f));
    if (ImGui::Button("RESET SYSTEM (Clear DB & Telemetry) ", ImVec2(-1, 40))) {
        test->reset();
        db->reset();
        log->Clear();
        log->AddLog("[SYSTEM] Full Reset Complete. DB Cleared. Telemetry Zeroed.\n ");
    }
    ImGui::PopStyleColor(3);
    ImGui::Dummy(ImVec2(0, 10));

    ImGui::TextColored(ImVec4(0.4f,0.8f,1.0f,1.0f), "PROTOCOL STATUS ");
    ImGui::Separator();

    // Settings
    static int time_mult_idx = 0;
    const char* time_mult_items[] = {"x1 ", "x2 ", "x3 ", "x5 ", "x10 ", "x60 ", "x600 "};
    const double time_mult_values[] = {1.0, 2.0, 3.0, 5.0, 10.0, 60.0, 600.0};
    if (ImGui::Combo("Time Multiplier ", &time_mult_idx, time_mult_items, IM_ARRAYSIZE(time_mult_items))) {
        test->setTimeMult(time_mult_values[time_mult_idx]);
    }
    ImGui::InputDouble("Sample Length (m) ", &t->s_length, 0.001, 0.01, "%.4f ");
    test->setSampleLength(t->s_length);
    ImGui::Dummy(ImVec2(0, 10));

    // Lock everything if measuring
    bool is_mes = test->isMeasuring();
    if (is_mes) {
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "MEASUREMENT IN PROGRESS... ");
        ImGui::BeginDisabled();
    }

    // 3. VACUUM
    bool vac_pumping = test->isVacuumPumping();
    bool vac_achieved = test->isVacuumAchieved();

    if (vac_pumping && !vac_achieved) {
        ImGui::BeginDisabled();
        ImGui::Button("PUMPING... ", ImVec2(-1, 40));
        ImGui::EndDisabled();
    } else if (vac_achieved) {
        if (ImGui::Button("VENT CHAMBER ", ImVec2(-1, 40))) {
            test->requestVent();
            log->AddLog("[PROTO] Venting Chamber -> Pressure recovering\n ");
        }
    } else {
        if (ImGui::Button("START VACUUM PUMP ", ImVec2(-1, 40))) {
            test->startClock();
            test->startVacuum();
            log->AddLog("[PROTO] Vacuum Pump -> ON\n ");
        }
    }
    ImGui::Dummy(ImVec2(0, 10));

    // 4. FURNACE
    if (!vac_achieved) ImGui::BeginDisabled(); 
    bool furnace_on = test->isFurnaceOn();

    if (furnace_on) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.3f, 0.0f, 1.0f));
        if (ImGui::Button("STOP FURNACE (Active Cooling) ", ImVec2(-1, 40))) {
            test->stopFurnace();
            log->AddLog("[PROTO] Furnace -> OFF. Active cooling initiated.\n ");
        }
        ImGui::PopStyleColor();
    } else {
        if (ImGui::Button("START FURNACE ", ImVec2(-1, 40))) {
            test->startFurnace(10.0);
            log->AddLog("[PROTO] Furnace -> ON (Heating to 1300K...)\n ");
        }
    }
    if (!vac_achieved) ImGui::EndDisabled();
    ImGui::Dummy(ImVec2(0, 10));

    // 5. MEASUREMENT
    if (is_mes) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.1f, 0.1f, 1.0f));
        ImGui::Button("RECORDING... ", ImVec2(-1, 40));
        ImGui::PopStyleColor();
    } else {
        if (!furnace_on || !vac_achieved) ImGui::BeginDisabled();
        if (ImGui::Button("START MEASUREMENT ", ImVec2(-1, 40))) {
            test->startMeasurement();
            log->AddLog("[PROTO] Laser Measurement -> ARMED\n ");
        }
        if (!furnace_on || !vac_achieved) ImGui::EndDisabled();
    }

    if (is_mes) ImGui::EndDisabled(); // Unlock buttons

    // --- TELEMETRY GRID LAYOUT ---
    ImGui::Separator();
    ImGui::Text("Telemetry & Results:");
    
    // Use 4 columns to create a 2x2 grid
    ImGui::Columns(4, "telemetry_grid", false);

    // Row 1: Temperature and Pressure
    ImGui::Text("Temp (K) "); ImGui::NextColumn();
    ImGui::InputDouble("##t", &t->temperature, 0, 0, "%.1f", ImGuiInputTextFlags_ReadOnly); ImGui::NextColumn();
    
    ImGui::Text("Pressure (Pa) "); ImGui::NextColumn();
    ImGui::InputDouble("##pr", &t->pressure, 0, 0, "%.2e", ImGuiInputTextFlags_ReadOnly); ImGui::NextColumn();

    // Row 2: Phase and Alpha
    ImGui::Text("Phase (rad) "); ImGui::NextColumn();
    ImGui::InputDouble("##p", &t->phase_diff, 0, 0, "%.4f", ImGuiInputTextFlags_ReadOnly); ImGui::NextColumn();
    
    ImGui::Text("Alpha (10^-6 K^-1) "); ImGui::NextColumn();
    ImGui::InputDouble("##a", &t->alpha, 0, 0, "%.4f", ImGuiInputTextFlags_ReadOnly); ImGui::NextColumn();

    ImGui::Columns(1);

    ImGui::End();
}

inline void myGui(Stand* test, DatabaseHandler* db) {
    static Telemetry t = test->get_telemetry();
    static ExampleAppLog log;
    static auto last_db_update = std::chrono::steady_clock::now();
    
    // Sync telemetry
    t = test->get_telemetry();

    // DB Logging
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::seconds>(now - last_db_update).count() >= 1) {
        db->write_Telemetry(test->get_telemetry());
        std::string db_log = db->read_Telemetry();
        if (!db_log.empty()) {
            log.AddLog("%s ", db_log.c_str());
        }
        last_db_update = now;
    }

    RenderControlPanel(test, db, &t, &log);

    ImGui::SetNextWindowSize(ImVec2(750, 950), ImGuiCond_FirstUseEver);
    ImGui::Begin("Instrument Schematic ");
    {
        ImVec2 p = ImGui::GetCursorScreenPos();
        DrawDilatometerSchematic(p, t.v_flag, test->isFurnaceOn(), test->isMeasuring());
        ImGui::Dummy(ImVec2(750, 900)); 
    }
    ImGui::End();

    log.Draw("System Logs & DB Output ");

    ImGui::Begin("Settings ");
    MyStyleSelector("Theme ");
    ImGui::End();
}
