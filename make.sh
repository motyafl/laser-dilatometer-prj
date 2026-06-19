#!/bin/bash
g++ src/main.cpp \
lib/imgui/imgui.cpp \
lib/imgui/imgui_draw.cpp \
lib/imgui/imgui_widgets.cpp \
lib/imgui/imgui_tables.cpp \
lib/imgui/backends/imgui_impl_glfw.cpp \
lib/imgui/backends/imgui_impl_opengl3.cpp \
-Isrc -Ilib -Ilib/imgui -Ilib/imgui/backends \
-lglfw -lGL -ldl -lpthread -lduckdb \
-o mySim
./mySim
