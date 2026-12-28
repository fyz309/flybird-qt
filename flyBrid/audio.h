#pragma once
#include <memory>
#include <cstdint>

class Audio {
public:
    enum Cue { Music, Flap, Score, Hit, Over, Count };
    Audio();
    ~Audio();
    void play(Cue cue);
    void toggleMute();
    void stop();
    bool isMuted() const { return muted; }
    bool available() const;
private:
    friend class Regression;
    bool playing(Cue cue) const;
    std::uint64_t samplesPlayed(Cue cue) const;
    struct Mixer;
    std::unique_ptr<Mixer> mixer;
    bool muted = false;
};
