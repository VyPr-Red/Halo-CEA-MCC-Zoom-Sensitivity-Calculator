#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#include <cstdio>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

#include "zoomsens_calc.h"

static void glfw_error_callback(int error, const char* description) {
    std::fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

int main(int, char**) {
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit())
        return 1;

    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(900, 700, "Halo Zoom Sensitivity Calculator", nullptr, nullptr);
    if (window == nullptr)
        return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // ---------------- App state (defaults taken from the original main()) ----------------
    float mainSens = 6.8f;
    float startingAngle = 5.3184394836f;
    float zoomFactor = 2.0f;
    int cCTurns1 = 1;
    int cCTurns2 = 1;
    int maxDots = 15;

    float targetAngle1 = 3.4001893997f;
    float targetAngle2 = 5.0436763763f;

    std::vector<zoomsens::ZoomSensManipResult> results;
    bool hasCalculated = false;
    std::string statusMessage;

    ImVec4 clear_color = ImVec4(0.10f, 0.10f, 0.11f, 1.00f);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin("ZoomSensMain", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        ImGui::TextWrapped("Halo CE (MCC) Zoom Sensitivity Calculator");
        ImGui::TextDisabled("Finds a zoom sensitivity value + dot counts that hit two target view angles exactly.");
        ImGui::Separator();

        ImGui::Columns(2, nullptr, false);

        ImGui::Text("Inputs");
        ImGui::Spacing();

        ImGui::SetNextItemWidth(200);
        ImGui::InputFloat("Main Sensitivity", &mainSens, 0.0f, 0.0f, "%.6f");
        ImGui::SetNextItemWidth(200);
        ImGui::InputFloat("Starting Angle (rad)", &startingAngle, 0.0f, 0.0f, "%.10f");
        ImGui::SetNextItemWidth(200);
        ImGui::InputFloat("Zoom Factor", &zoomFactor, 0.0f, 0.0f, "%.4f");

        ImGui::Spacing();
        ImGui::SetNextItemWidth(200);
        ImGui::InputInt("CCW Turns for Target 1", &cCTurns1);
        ImGui::SetNextItemWidth(200);
        ImGui::InputInt("Total CCW Turns for Target 2", &cCTurns2);
        ImGui::SetNextItemWidth(200);
        ImGui::InputInt("Max Dots to Search", &maxDots);
        if (maxDots < 1) maxDots = 1;
        if (maxDots > 60) maxDots = 60; // guard against runaway O(n^3) search

        ImGui::Spacing();
        ImGui::SetNextItemWidth(200);
        ImGui::InputFloat("Target Angle 1 (rad)", &targetAngle1, 0.0f, 0.0f, "%.10f");
        ImGui::SetNextItemWidth(200);
        ImGui::InputFloat("Target Angle 2 (rad)", &targetAngle2, 0.0f, 0.0f, "%.10f");

        ImGui::Spacing();
        ImGui::Spacing();

        if (ImGui::Button("Calculate", ImVec2(150, 32))) {
            float viewAngleIncrement = zoomsens::viewAngleIncrementFinder(mainSens);
            results = zoomsens::calcZoomSensManip(
                viewAngleIncrement, startingAngle,
                targetAngle1, targetAngle2,
                zoomFactor, cCTurns1, cCTurns2, maxDots
            );
            hasCalculated = true;
            statusMessage = results.empty()
                ? "No manipulations found for these inputs."
                : (std::to_string(results.size()) + " result(s) found.");
        }

        if (hasCalculated) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", statusMessage.c_str());
        }

        ImGui::NextColumn();

        ImGui::Text("Results");
        ImGui::Spacing();

        if (!results.empty()) {
            static ImGuiTableFlags tableFlags =
                ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY;

            ImVec2 outerSize(0.0f, ImGui::GetContentRegionAvail().y - 40.0f);
            if (ImGui::BeginTable("resultsTable", 3, tableFlags, outerSize)) {
                ImGui::TableSetupColumn("Zoom Sensitivity");
                ImGui::TableSetupColumn("Dots to 1st Angle");
                ImGui::TableSetupColumn("2nd Angle Extra Dots");
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableHeadersRow();

                for (auto& r : results) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%.9f", r.ZoomSensitivityValue);
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%d", r.DotsToFirstAngle);
                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%d", r.SecondAngleExtraDots);
                }
                ImGui::EndTable();
            }

            if (ImGui::Button("Copy results as text", ImVec2(200, 28))) {
                std::ostringstream oss;
                oss << std::setprecision(9);
                for (auto& r : results) {
                    oss << "Zoom Sensitivity Value: " << r.ZoomSensitivityValue << "\n";
                    oss << "Dots to first angle: " << r.DotsToFirstAngle << "\n";
                    oss << "Additional dots to second angle: " << r.SecondAngleExtraDots << "\n";
                    oss << "------------------------------------------\n";
                }
                ImGui::SetClipboardText(oss.str().c_str());
            }
        } else if (hasCalculated) {
            ImGui::TextDisabled("No results to show. Try increasing Max Dots or check your angles.");
        } else {
            ImGui::TextDisabled("Press Calculate to run the search.");
        }

        ImGui::Columns(1);
        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
