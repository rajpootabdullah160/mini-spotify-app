// MusicPlayer.hpp
#ifndef MUSICPLAYER_HPP
#define MUSICPLAYER_HPP

#include <SFML/Audio.hpp>
#include <string>

class MusicPlayer {
private:
    sf::Music music;

public:
    bool load(const std::string& filePath) {
        return music.openFromFile(filePath);
    }

    void play() {
        music.play();
    }

    void pause() {
        music.pause();
    }

    void stop() {
        music.stop();
    }

    bool isPlaying() const {
        return music.getStatus() == sf::Music::Playing;
    }
};

#endif // MUSICPLAYER_HPP
