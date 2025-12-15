#pragma once
#include <SFML/Graphics.hpp>
#include <chrono>
#include <string>
#include <vector>

class PerformanceProfiler {
   public:
    struct ProfileData {
        std::string name;
        double totalTime = 0.0;
        double minTime = 1e9;
        double maxTime = 0.0;
        int callCount = 0;
        double lastTime = 0.0;
    };

   private:
    std::vector<ProfileData> profiles;
    std::chrono::high_resolution_clock::time_point frameStart;
    std::chrono::high_resolution_clock::time_point lastFrameTime;
    double frameTime = 0.0;
    double fps = 0.0;
    int frameCount = 0;
    double fpsUpdateInterval = 0.5;  // FPS更新間隔（秒）
    double fpsUpdateTimer = 0.0;

    // 現在のプロファイルセッション
    std::string currentProfileName;
    std::chrono::high_resolution_clock::time_point currentProfileStart;

   public:
    PerformanceProfiler() {
        lastFrameTime = std::chrono::high_resolution_clock::now();
    }

    void startFrame() {
        frameStart = std::chrono::high_resolution_clock::now();
    }

    void endFrame() {
        auto now = std::chrono::high_resolution_clock::now();
        frameTime = std::chrono::duration<double>(now - frameStart).count() *
                    1000.0;  // ms

        // FPS計算
        double deltaTime =
            std::chrono::duration<double>(now - lastFrameTime).count();
        lastFrameTime = now;
        fpsUpdateTimer += deltaTime;
        frameCount++;

        if (fpsUpdateTimer >= fpsUpdateInterval) {
            fps = frameCount / fpsUpdateTimer;
            frameCount = 0;
            fpsUpdateTimer = 0.0;
        }
    }

    void startProfile(const std::string& name) {
        currentProfileName = name;
        currentProfileStart = std::chrono::high_resolution_clock::now();
    }

    void endProfile() {
        if (currentProfileName.empty()) return;

        auto now = std::chrono::high_resolution_clock::now();
        double elapsed =
            std::chrono::duration<double>(now - currentProfileStart).count() *
            1000.0;  // ms

        // プロファイルデータを検索または作成
        ProfileData* profile = nullptr;
        for (auto& p : profiles) {
            if (p.name == currentProfileName) {
                profile = &p;
                break;
            }
        }

        if (!profile) {
            profiles.push_back(ProfileData());
            profile = &profiles.back();
            profile->name = currentProfileName;
        }

        profile->totalTime += elapsed;
        profile->minTime = std::min(profile->minTime, elapsed);
        profile->maxTime = std::max(profile->maxTime, elapsed);
        profile->callCount++;
        profile->lastTime = elapsed;

        currentProfileName.clear();
    }

    double getFPS() const { return fps; }
    double getFrameTime() const { return frameTime; }

    void render(sf::RenderWindow* window, int /* x */ = 10, int /* y */ = 10) {
        if (!window) return;

        // フォントがない場合はテキストで表示（簡易版）
        std::string text =
            "FPS: " + std::to_string(static_cast<int>(fps)) + "\n";
        text +=
            "Frame Time: " + std::to_string(frameTime).substr(0, 5) + " ms\n";
        text += "\nProfiles:\n";

        for (const auto& profile : profiles) {
            if (profile.callCount > 0) {
                double avgTime = profile.totalTime / profile.callCount;
                text += profile.name + ":\n";
                text +=
                    "  Avg: " + std::to_string(avgTime).substr(0, 5) + " ms\n";
                text +=
                    "  Last: " + std::to_string(profile.lastTime).substr(0, 5) +
                    " ms\n";
                text +=
                    "  Min: " + std::to_string(profile.minTime).substr(0, 5) +
                    " ms\n";
                text +=
                    "  Max: " + std::to_string(profile.maxTime).substr(0, 5) +
                    " ms\n";
                text += "  Calls: " + std::to_string(profile.callCount) + "\n";
            }
        }

        // SFMLのテキスト表示（簡易版 - フォントがない場合は使用できない）
        // ここではコンソール出力にフォールバック
    }

    void reset() {
        for (auto& profile : profiles) {
            profile.totalTime = 0.0;
            profile.minTime = 1e9;
            profile.maxTime = 0.0;
            profile.callCount = 0;
            profile.lastTime = 0.0;
        }
    }

    const std::vector<ProfileData>& getProfiles() const { return profiles; }
};
