// Playlist.hpp
#ifndef PLAYLIST_HPP
#define PLAYLIST_HPP

#include "Song.cpp"
#include <queue>

class Playlist {
private:
    std::queue<Song*> songs;

public:
    void addSong(Song* song) {
        songs.push(song);
    }

    Song* getNextSong() {
        if (songs.empty()) return nullptr;
        Song* next = songs.front();
        songs.pop();
        return next;
    }

    bool isEmpty() const {
        return songs.empty();
    }
};

#endif // PLAYLIST_HPP
