#include "AudioManager.h"
#pragma comment(lib, "winmm.lib")
#include <mmsystem.h>

namespace {
    const float HUT_CX = -44.0f; // íØÇÈÞ BASE_CX + SHIFT_X ÇáÍÇáí
    const float HUT_CZ = 46.0f; // íØÇÈÞ BASE_CZ + SHIFT_Z ÇáÍÇáí
    const float HUT_HALF_W = 5.0f;
}

void AudioManager::init() {
    m_muted = false;
    m_currentMode = Mode::None;
}

void AudioManager::toggleMute() {
    m_muted = !m_muted;
    if (m_muted) {
        PlaySoundW(nullptr, nullptr, 0);
        m_currentMode = Mode::None;
    }
}

void AudioManager::playMode(Mode mode) {
    if (m_muted || mode == m_currentMode) return;

    m_currentMode = mode;
    switch (mode) {
    case Mode::Outside:
        PlaySoundW(L"assets/audio/ocean_ambient.wav", nullptr, SND_FILENAME | SND_ASYNC | SND_LOOP);
        break;
    case Mode::Inside:
        PlaySoundW(L"assets/audio/hut_ambience.wav", nullptr, SND_FILENAME | SND_ASYNC | SND_LOOP);
        break;
    case Mode::Launch:
        PlaySoundW(L"assets/audio/rocket_launch.wav", nullptr, SND_FILENAME | SND_ASYNC);
        break;
    default:
        break;
    }
}

void AudioManager::update(float camX, float camY, float camZ, bool launchActive) {
    (void)camY;
    if (m_muted) return;

    if (launchActive) {
        playMode(Mode::Launch);
        return;
    }

    bool insideHut = (camX >= HUT_CX - HUT_HALF_W && camX <= HUT_CX + HUT_HALF_W &&
        camZ >= HUT_CZ - HUT_HALF_W && camZ <= HUT_CZ + HUT_HALF_W);

    playMode(insideHut ? Mode::Inside : Mode::Outside);
}

void AudioManager::shutdown() {
    PlaySoundW(nullptr, nullptr, 0);
    m_currentMode = Mode::None;
}