#include <MainApplication.hpp>
#include <cstdio>
#include <string>

namespace {
    constexpr s32 MusicFadeInMs = 800;
    constexpr s32 MusicFadeOutMs = 800;
}

void MainApplication::OnLoad() {
    this->joycon_led.Start();
    // Request only the decoder we need. Requiring every optional mixer codec can
    // make audio initialization fail even when MP3 playback itself is available.
    this->audio_initialized = pu::audio::Initialize(MIX_INIT_MP3);
    if (this->audio_initialized) {
        this->splash_music = pu::audio::OpenMusic("romfs:/boot.mp3");
        if (this->splash_music != nullptr) {
            pu::audio::PlayMusicWithFadeIn(this->splash_music, -1, MusicFadeInMs);
        } else {
            std::fprintf(stderr, " Bonk! Failed: %s\n", Mix_GetError());
        }
    } else {
        std::fprintf(stderr, "Bonk Initialization: %s\n", Mix_GetError());
    }
    this->splash_screen = SplashScreen::New();
    this->home_screen = HomeScreen::New();
    this->home_screen->SetExitCallback([this]() { this->Close(); });
    this->home_screen->SetDialogCallback([this](
        const std::string &title,
        const std::string &content,
        const std::vector<std::string> &options,
        const bool use_last_as_cancel
    ) {
        return this->CreateShowDialog(title, content, options, use_last_as_cancel);
    });
    ProjectState project;
    std::string project_error;
    if (ProjectFileService::Load("sdmc:/switch/qgis-nx/qgis-nx.qgz", project, project_error)) {
        this->home_screen->LoadProject(project);
    }
    this->LoadLayout(this->splash_screen);

    this->SetOnInput([this](const u64, const u64, const u64, const pu::ui::TouchPoint) {
        this->Update();
    });
}

void MainApplication::Update() {
    this->joycon_led.Update();
    if (this->splash_finished) {
        return;
    }
    this->home_screen->UpdateStartupLoading();
    this->splash_screen->SetProgress(this->home_screen->GetStartupProgress());

    if (this->home_screen->IsStartupLoadingComplete()) {
        this->splash_finished = true;
        if (this->splash_music != nullptr) {
            pu::audio::FadeOutMusic(MusicFadeOutMs);
            pu::audio::StopMusic();
            pu::audio::DestroyMusic(this->splash_music);
        }
        this->LoadLayout(this->home_screen);
    }
}

void MainApplication::Shutdown() {
    if (this->home_screen) {
        std::string error;
        if (!ProjectFileService::Save("sdmc:/switch/qgis-nx/qgis-nx.qgz", this->home_screen->CreateProjectState(), error)) {
            std::fprintf(stderr, "QGIS Nx project save failed: %s\n", error.c_str());
        }
    }
    this->joycon_led.Stop();
    if (this->audio_initialized) {
        if (this->splash_music != nullptr) {
            pu::audio::StopMusic();
            pu::audio::DestroyMusic(this->splash_music);
        }
        pu::audio::Finalize();
        this->audio_initialized = false;
    }
}
