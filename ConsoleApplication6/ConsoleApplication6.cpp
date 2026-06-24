#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <filesystem>
#include <vector>
#include <queue>
#include <stack>
#include <string>
#include <algorithm>
#include <functional>

namespace fs = std::filesystem;

// Song structure
struct Song {
    std::string title;
    std::string artist;
    std::string path;
    sf::Time duration;
    bool operator==(const Song& other) const {
        return path == other.path;
    }
};

// Node for linked list playlists
struct PlaylistNode {
    std::string name;
    std::vector<Song> songs;
    PlaylistNode* next;
};

// Music Player Class
class MusicPlayer {
private:
    sf::RenderWindow window;
    sf::Music music;
    sf::Font font;

    std::vector<Song> allSongs;       // All songs loaded from assets
    std::queue<Song> currentQueue;    // Play queue (FIFO)
    std::stack<Song> recentlyPlayed;  // Recently played (LIFO)

    PlaylistNode* playlists;           // Linked list of playlists
    bool isPlaying;
    float volume;
    Song currentSong;

    // GUI Elements positions and sizes
    sf::RectangleShape playButton, pauseButton, nextButton, prevButton;
    sf::RectangleShape volumeBar, volumeIndicator, progressBar, progressIndicator;

    // Left sidebar for songs list
    sf::RectangleShape songListArea;
    int songListScrollOffset;          // For scrolling song list
    const int songItemHeight = 30;
    int selectedSongIndex = -1;        // Selected song in all songs list

    // Playlist GUI
    sf::RectangleShape playlistArea;
    int selectedPlaylistIndex = 0;     // Selected playlist index
    int playlistScrollOffset = 0;
    std::vector<std::string> playlistNamesCache; // Cache for playlists

    // Text elements
    sf::Text nowPlayingText, artistText, timeText;
    sf::Text songListTitle, playlistListTitle;
    sf::Text volumeText;

    // Input state for playlist creation
    bool creatingPlaylist = false;
    std::string newPlaylistName;
    sf::Text inputText;

    // Helpers to get playlist vector from linked list
    std::vector<PlaylistNode*> getPlaylistsVector() {
        std::vector<PlaylistNode*> result;
        PlaylistNode* cur = playlists;
        while (cur) {
            result.push_back(cur);
            cur = cur->next;
        }
        return result;
    }

    // Load songs from folder (assets)
    void loadSongsFromFolder(const std::string& folderPath) {
        allSongs.clear();
        for (const auto& entry : fs::directory_iterator(folderPath)) {
            if (entry.is_regular_file()) {
                auto ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".ogg" || ext == ".wav" || ext == ".flac" || ext == ".mp3") {
                    Song song;
                    song.path = entry.path().string();
                    song.title = entry.path().stem().string();
                    song.artist = "Unknown Artist"; // Could extract metadata later

                    // Try to open song with sf::Music to get duration
                    sf::Music tmp;
                    if (tmp.openFromFile(song.path)) {
                        song.duration = tmp.getDuration();
                    }

                    allSongs.push_back(song);
                }
            }
        }
        // Create default playlist "All Songs"
        clearPlaylists();
        playlists = new PlaylistNode{ "All Songs", allSongs, nullptr };
    }

    void clearPlaylists() {
        while (playlists) {
            PlaylistNode* next = playlists->next;
            delete playlists;
            playlists = next;
        }
    }

    void initializeGUI() {
        // Load system font (use Arial from Windows fonts for example)
        if (!font.loadFromFile("C:\\Windows\\Fonts\\arial.ttf")) {
            std::cerr << "Failed to load system font (arial.ttf). Please place arial.ttf in the working directory or adjust path.\n";
            exit(1);
        }

        // Setup buttons size & position
        playButton.setSize({ 50, 50 });
        playButton.setPosition(360, 520);
        playButton.setFillColor(sf::Color::Green);

        pauseButton.setSize({ 50, 50 });
        pauseButton.setPosition(420, 520);
        pauseButton.setFillColor(sf::Color::Red);

        nextButton.setSize({ 50, 50 });
        nextButton.setPosition(480, 520);
        nextButton.setFillColor(sf::Color::Blue);

        prevButton.setSize({ 50, 50 });
        prevButton.setPosition(300, 520);
        prevButton.setFillColor(sf::Color::Blue);

        volumeBar.setSize({ 150, 10 });
        volumeBar.setPosition(650, 535);
        volumeBar.setFillColor(sf::Color(100, 100, 100));

        volumeIndicator.setSize({ 10, 20 });
        volumeIndicator.setFillColor(sf::Color::White);
        volumeIndicator.setPosition(volumeBar.getPosition().x + (volume / 100.0f) * volumeBar.getSize().x - 5,
            volumeBar.getPosition().y - 5);

        progressBar.setSize({ 500, 5 });
        progressBar.setPosition(150, 480);
        progressBar.setFillColor(sf::Color(100, 100, 100));

        progressIndicator.setSize({ 8, 20 });
        progressIndicator.setFillColor(sf::Color::White);
        progressIndicator.setPosition(progressBar.getPosition());

        // Left sidebar for songs list (300px wide)
        songListArea.setSize({ 300, 600 });
        songListArea.setPosition(0, 0);
        songListArea.setFillColor(sf::Color(40, 40, 40));

        playlistArea.setSize({ 200, 600 });
        playlistArea.setPosition(600, 0);
        playlistArea.setFillColor(sf::Color(60, 60, 60));

        // Text setup
        nowPlayingText.setFont(font);
        nowPlayingText.setCharacterSize(22);
        nowPlayingText.setFillColor(sf::Color::White);
        nowPlayingText.setPosition(150, 430);

        artistText.setFont(font);
        artistText.setCharacterSize(18);
        artistText.setFillColor(sf::Color::White);
        artistText.setPosition(150, 460);

        timeText.setFont(font);
        timeText.setCharacterSize(18);
        timeText.setFillColor(sf::Color::White);
        timeText.setPosition(660, 510);

        volumeText.setFont(font);
        volumeText.setCharacterSize(14);
        volumeText.setFillColor(sf::Color::White);
        volumeText.setString("Volume");
        volumeText.setPosition(volumeBar.getPosition().x, volumeBar.getPosition().y - 20);

        songListTitle.setFont(font);
        songListTitle.setCharacterSize(20);
        songListTitle.setFillColor(sf::Color::White);
        songListTitle.setString("All Songs");
        songListTitle.setPosition(10, 10);

        playlistListTitle.setFont(font);
        playlistListTitle.setCharacterSize(20);
        playlistListTitle.setFillColor(sf::Color::White);
        playlistListTitle.setString("Playlists");
        playlistListTitle.setPosition(610, 10);

        inputText.setFont(font);
        inputText.setCharacterSize(18);
        inputText.setFillColor(sf::Color::White);
        inputText.setPosition(610, 560);
    }

    void playSong(const Song& song) {
        if (music.openFromFile(song.path)) {
            music.play();
            isPlaying = true;
            currentSong = song;
            nowPlayingText.setString("Now Playing: " + song.title);
            artistText.setString("Artist: " + song.artist);

            recentlyPlayed.push(song);
        }
    }

    void nextSong() {
        if (!currentQueue.empty()) {
            Song next = currentQueue.front();
            currentQueue.pop();
            playSong(next);
        }
    }

    void previousSong() {
        if (!recentlyPlayed.empty()) {
            Song prev = recentlyPlayed.top();
            recentlyPlayed.pop();
            playSong(prev);
        }
    }

    void updateProgressBar() {
        if (isPlaying) {
            float totalSec = music.getDuration().asSeconds();
            if (totalSec <= 0) return;

            float progress = music.getPlayingOffset().asSeconds() / totalSec;
            if (progress > 1.f) progress = 1.f;

            progressIndicator.setPosition(
                progressBar.getPosition().x + progress * progressBar.getSize().x - progressIndicator.getSize().x / 2,
                progressBar.getPosition().y - (progressIndicator.getSize().y - progressBar.getSize().y) / 2
            );

            int currentSec = static_cast<int>(music.getPlayingOffset().asSeconds());
            int totalDurationSec = static_cast<int>(totalSec);
            timeText.setString(
                std::to_string(currentSec / 60) + ":" + (currentSec % 60 < 10 ? "0" : "") + std::to_string(currentSec % 60) +
                " / " +
                std::to_string(totalDurationSec / 60) + ":" + (totalDurationSec % 60 < 10 ? "0" : "") + std::to_string(totalDurationSec % 60)
            );
        }
    }

    void handleScroll(int delta) {
        // Scroll song list only
        songListScrollOffset -= delta * songItemHeight / 2;
        if (songListScrollOffset < 0) songListScrollOffset = 0;

        int maxOffset = std::max(0, static_cast<int>(allSongs.size()) * songItemHeight - static_cast<int>(songListArea.getSize().y) + 40);
        if (songListScrollOffset > maxOffset) songListScrollOffset = maxOffset;
    }

    void drawSongList() {
        window.draw(songListArea);
        window.draw(songListTitle);

        sf::RectangleShape highlight;
        highlight.setFillColor(sf::Color(100, 100, 255, 150));
        highlight.setSize({ (float)songListArea.getSize().x, (float)songItemHeight });

        int startIndex = songListScrollOffset / songItemHeight;
        int yOffset = 40 - (songListScrollOffset % songItemHeight);

        for (size_t i = startIndex; i < allSongs.size(); ++i) {
            if (yOffset > (int)songListArea.getSize().y) break;

            sf::Text songText;
            songText.setFont(font);
            songText.setCharacterSize(18);
            songText.setFillColor(i == (size_t)selectedSongIndex ? sf::Color::Yellow : sf::Color::White);
            songText.setString(allSongs[i].title);
            songText.setPosition(10, yOffset);

            if ((int)i == selectedSongIndex) {
                highlight.setPosition(0, (float)yOffset);
                window.draw(highlight);
            }

            window.draw(songText);
            yOffset += songItemHeight;
        }
    }

    void drawPlaylistArea() {
        window.draw(playlistArea);
        window.draw(playlistListTitle);

        auto playlistVec = getPlaylistsVector();

        // Draw playlists
        int y = 40;
        int maxVisible = (int)(playlistArea.getSize().y - 50) / songItemHeight;

        for (int i = 0; i < (int)playlistVec.size() && i < maxVisible; ++i) {
            sf::Text pText;
            pText.setFont(font);
            pText.setCharacterSize(18);
            pText.setFillColor(i == selectedPlaylistIndex ? sf::Color::Yellow : sf::Color::White);
            pText.setString(playlistVec[i]->name + " (" + std::to_string(playlistVec[i]->songs.size()) + ")");
            pText.setPosition(610, (float)y);
            window.draw(pText);
            y += songItemHeight;
        }

        // Draw "Create Playlist" text
        sf::Text createText;
        createText.setFont(font);
        createText.setCharacterSize(16);
        createText.setFillColor(sf::Color::Cyan);
        createText.setString("Click 'N' to create playlist");
        createText.setPosition(610, window.getSize().y - 30);
        window.draw(createText);

        // If creating playlist, draw input box
        if (creatingPlaylist) {
            sf::RectangleShape inputBox;
            inputBox.setSize({ 180, 25 });
            inputBox.setFillColor(sf::Color(20, 20, 20));
            inputBox.setOutlineColor(sf::Color::White);
            inputBox.setOutlineThickness(1);
            inputBox.setPosition(610, window.getSize().y - 60);
            window.draw(inputBox);

            inputText.setString(newPlaylistName + "_");
            window.draw(inputText);
        }
    }

    // Add selected song to selected playlist
    void addSelectedSongToPlaylist() {
        if (selectedSongIndex < 0 || selectedSongIndex >= (int)allSongs.size()) return;

        auto playlistVec = getPlaylistsVector();
        if (selectedPlaylistIndex < 0 || selectedPlaylistIndex >= (int)playlistVec.size()) return;

        PlaylistNode* pl = playlistVec[selectedPlaylistIndex];
        Song& song = allSongs[selectedSongIndex];

        // Avoid duplicate in playlist
        auto it = std::find(pl->songs.begin(), pl->songs.end(), song);
        if (it == pl->songs.end()) {
            pl->songs.push_back(song);
            std::cout << "Added '" << song.title << "' to playlist '" << pl->name << "'\n";
        }
    }

    // Add selected song to queue
    void addSelectedSongToQueue() {
        if (selectedSongIndex < 0 || selectedSongIndex >= (int)allSongs.size()) return;
        currentQueue.push(allSongs[selectedSongIndex]);
        std::cout << "Added '" << allSongs[selectedSongIndex].title << "' to queue\n";
    }

    void handleEvents() {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::MouseWheelScrolled) {
                if (event.mouseWheelScroll.wheel == sf::Mouse::VerticalWheel) {
                    handleScroll((int)event.mouseWheelScroll.delta);
                }
            }

            if (event.type == sf::Event::MouseButtonPressed) {
                sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

                // Left sidebar song list click
                if (songListArea.getGlobalBounds().contains(mousePos)) {
                    int yRelative = (int)(mousePos.y - songListArea.getPosition().y) + songListScrollOffset;
                    int index = yRelative / songItemHeight;
                    if (index >= 0 && index < (int)allSongs.size()) {
                        selectedSongIndex = index;
                        // Immediately play song when clicked
                        playSong(allSongs[selectedSongIndex]);
                    }
                }

                // Playlist area click to select playlist
                if (playlistArea.getGlobalBounds().contains(mousePos)) {
                    int yRelative = (int)(mousePos.y - playlistArea.getPosition().y) - 40;
                    if (yRelative >= 0) {
                        int idx = yRelative / songItemHeight;
                        auto playlistVec = getPlaylistsVector();
                        if (idx >= 0 && idx < (int)playlistVec.size()) {
                            selectedPlaylistIndex = idx;
                        }
                    }
                }

                // Buttons
                if (playButton.getGlobalBounds().contains(mousePos)) {
                    if (!isPlaying && music.getStatus() == sf::Music::Paused) {
                        music.play();
                        isPlaying = true;
                    }
                }
                if (pauseButton.getGlobalBounds().contains(mousePos)) {
                    if (isPlaying) {
                        music.pause();
                        isPlaying = false;
                    }
                }
                if (nextButton.getGlobalBounds().contains(mousePos)) {
                    nextSong();
                }
                if (prevButton.getGlobalBounds().contains(mousePos)) {
                    previousSong();
                }

                // Volume bar click
                if (volumeBar.getGlobalBounds().contains(mousePos)) {
                    volume = (mousePos.x - volumeBar.getPosition().x) / volumeBar.getSize().x * 100.0f;
                    volume = std::max(0.f, std::min(100.f, volume));
                    music.setVolume(volume);
                    volumeIndicator.setPosition(volumeBar.getPosition().x + (volume / 100.f) * volumeBar.getSize().x - 5,
                        volumeIndicator.getPosition().y);
                }
            }

            if (event.type == sf::Event::KeyPressed) {
                // 'N' starts playlist creation input
                if (event.key.code == sf::Keyboard::N && !creatingPlaylist) {
                    creatingPlaylist = true;
                    newPlaylistName.clear();
                }

                if (creatingPlaylist) {
                    if (event.key.code == sf::Keyboard::Enter) {
                        // Add new playlist
                        if (!newPlaylistName.empty()) {
                            PlaylistNode* newPl = new PlaylistNode{ newPlaylistName, {}, nullptr };
                            // Insert at end
                            if (!playlists) {
                                playlists = newPl;
                            }
                            else {
                                PlaylistNode* cur = playlists;
                                while (cur->next) cur = cur->next;
                                cur->next = newPl;
                            }
                            creatingPlaylist = false;
                        }
                    }
                    else if (event.key.code == sf::Keyboard::Escape) {
                        creatingPlaylist = false;
                    }
                }
            }

            if (event.type == sf::Event::TextEntered && creatingPlaylist) {
                if (event.text.unicode == 8) { // backspace
                    if (!newPlaylistName.empty()) newPlaylistName.pop_back();
                }
                else if (event.text.unicode < 128 && event.text.unicode >= 32) {
                    newPlaylistName += static_cast<char>(event.text.unicode);
                }
            }

            // Keyboard shortcuts for adding to playlist or queue
            if (event.type == sf::Event::KeyPressed && !creatingPlaylist) {
                if (event.key.code == sf::Keyboard::A) { // Add selected song to playlist
                    addSelectedSongToPlaylist();
                }
                if (event.key.code == sf::Keyboard::Q) { // Add selected song to queue
                    addSelectedSongToQueue();
                }
            }
        }
    }

    void drawButtons() {
        window.draw(playButton);
        window.draw(pauseButton);
        window.draw(nextButton);
        window.draw(prevButton);

        // Labels on buttons
        sf::Text playLabel("Play", font, 16);
        playLabel.setPosition(playButton.getPosition().x + 5, playButton.getPosition().y + 15);
        playLabel.setFillColor(sf::Color::Black);
        window.draw(playLabel);

        sf::Text pauseLabel("Pause", font, 16);
        pauseLabel.setPosition(pauseButton.getPosition().x + 5, pauseButton.getPosition().y + 15);
        pauseLabel.setFillColor(sf::Color::Black);
        window.draw(pauseLabel);

        sf::Text nextLabel("Next", font, 16);
        nextLabel.setPosition(nextButton.getPosition().x + 5, nextButton.getPosition().y + 15);
        nextLabel.setFillColor(sf::Color::Black);
        window.draw(nextLabel);

        sf::Text prevLabel("Prev", font, 16);
        prevLabel.setPosition(prevButton.getPosition().x + 5, prevButton.getPosition().y + 15);
        prevLabel.setFillColor(sf::Color::Black);
        window.draw(prevLabel);
    }

public:
    MusicPlayer() : window(sf::VideoMode(800, 600), "SFML Music Player"), playlists(nullptr), isPlaying(false), volume(50.f), songListScrollOffset(0) {
        loadSongsFromFolder("assets"); // Load all songs from assets folder
        initializeGUI();
        music.setVolume(volume);
    }

    ~MusicPlayer() {
        clearPlaylists();
    }

    void run() {
        while (window.isOpen()) {
            handleEvents();

            // Auto play next song if current finished
            if (isPlaying && music.getStatus() == sf::Music::Stopped) {
                nextSong();
            }

            updateProgressBar();

            window.clear(sf::Color(20, 20, 20));

            drawSongList();
            drawPlaylistArea();

            drawButtons();

            window.draw(nowPlayingText);
            window.draw(artistText);
            window.draw(timeText);
            window.draw(volumeText);
            window.draw(volumeBar);
            window.draw(volumeIndicator);
            window.draw(progressBar);
            window.draw(progressIndicator);

            window.display();
        }
    }
};

int main() {
    MusicPlayer player;
    player.run();
    return 0;
}
