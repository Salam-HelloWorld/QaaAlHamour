#pragma once
#include <windows.h>

class AudioManager {
public:
    void init();
    void update(float camX, float camY, float camZ, bool launchActive);
    void toggleMute();
    bool isMuted() const { return m_muted; }
    void shutdown();

private:
    enum class Mode {
        None,
        Outside,
        Inside,
        Launch
    };

    bool m_muted ;
    Mode m_currentMode ;

    void playMode(Mode mode);
};