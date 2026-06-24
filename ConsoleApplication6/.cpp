// Required headers
#include <SFML/Graphics.hpp> // For GUI elements (windows, shapes, text)
#include <SFML/Audio.hpp>    // For music playback
#include <iostream>          // For console output (e.g., error messages)
#include <vector>            // For dynamic arrays (e.g., storing UI texts, stack, queue)
#include <string>            // For string manipulation
#include <filesystem>        // C++17 for directory scanning (to load music files)
#include <memory>            // For smart pointers (e.g., std::unique_ptr if used for nodes, though raw pointers used here)
#include <algorithm>         // For std::transform (case-insensitive search)
#include <deque>             // For std::deque used in Queue
#include <cstdio>            // For sprintf_s

// Forward declarations to avoid circular dependencies
class Song;
template <typename T> class Node;
template <typename T> class DoublyLinkedList;
template <typename T> class TreeNode;
template <typename T> class BinarySearchTree;
template <typename T> class Stack;
template <typename T> class Queue;
class Playlist;
class MusicPlayerApp;

// --- 1. Song Class ---
// Represents a single music track with its details.
class Song {
public:
    std::string filePath; // Full path to the music file
    std::string title;    // Display title of the song
    std::string artist;   // Artist name (simplified, derived from filename for now)
    sf::Time duration;    // Duration of the song (can be loaded when played)

    // Constructor to initialize a Song object
    Song(const std::string& path, const std::string& name, const std::string& art = "Unknown Artist", sf::Time dur = sf::Time::Zero)
        : filePath(path), title(name), artist(art), duration(dur) {
    }

    // Comparison operators for sorting and searching (e.g., in BinarySearchTree)
    bool operator<(const Song& other) const { return title < other.title; }
    bool operator>(const Song& other) const { return title > other.title; }
    bool operator==(const Song& other) const { return filePath == other.filePath; }
    bool operator!=(const Song& other) const { return !(*this == other); }
};

// --- 2. Doubly Linked List (for songs within a playlist) ---
// A generic Node class for the DoublyLinkedList.
template <typename T>
class Node {
public:
    T data;
    Node<T>* next;
    Node<T>* prev;

    Node(const T& val) : data(val), next(nullptr), prev(nullptr) {}
};

// A generic DoublyLinkedList implementation.
template <typename T>
class DoublyLinkedList {
public:
    Node<T>* head;
    Node<T>* tail;
    int size;

    DoublyLinkedList() : head(nullptr), tail(nullptr), size(0) {}

    ~DoublyLinkedList() {
        Node<T>* current = head;
        while (current) {
            Node<T>* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        head = nullptr;
        tail = nullptr;
        size = 0;
    }

    void add(const T& val) {
        Node<T>* newNode = new Node<T>(val);
        if (!head) {
            head = tail = newNode;
        }
        else {
            tail->next = newNode;
            newNode->prev = tail;
            tail = newNode;
        }
        size++;
    }

    bool remove(const T& val) {
        Node<T>* current = head;
        while (current) {
            if (current->data == val) {
                if (current->prev) {
                    current->prev->next = current->next;
                }
                else {
                    head = current->next;
                }
                if (current->next) {
                    current->next->prev = current->prev;
                }
                else {
                    tail = current->prev;
                }
                delete current;
                size--;
                return true;
            }
            current = current->next;
        }
        return false;
    }

    T* get(int index) {
        if (index < 0 || index >= size) return nullptr;
        Node<T>* current = head;
        for (int i = 0; i < index; ++i) {
            current = current->next;
        }
        return &(current->data);
    }

    void clear() {
        Node<T>* current = head;
        while (current) {
            Node<T>* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        head = nullptr;
        tail = nullptr;
        size = 0;
    }
};

// --- 3. Binary Search Tree (for searching songs) ---
template <typename T>
class TreeNode {
public:
    T data;
    TreeNode<T>* left;
    TreeNode<T>* right;

    TreeNode(const T& val) : data(val), left(nullptr), right(nullptr) {}
};

template <typename T>
class BinarySearchTree {
private:
    TreeNode<T>* root;

    TreeNode<T>* insert(TreeNode<T>* node, const T& val) {
        if (!node) return new TreeNode<T>(val);
        if (val < node->data) node->left = insert(node->left, val);
        else if (val > node->data) node->right = insert(node->right, val);
        return node;
    }

    void inorderTraversal(TreeNode<T>* node, std::vector<T>& result) const {
        if (node) {
            inorderTraversal(node->left, result);
            result.push_back(node->data);
            inorderTraversal(node->right, result);
        }
    }

    void clear(TreeNode<T>* node) {
        if (node) {
            clear(node->left);
            clear(node->right);
            delete node;
        }
    }

    void searchByPartialTitleRecursive(TreeNode<T>* node, const std::string& partialTitle, std::vector<T>& results) const {
        if (!node) return;

        std::string nodeTitleLower = node->data.title;
        std::transform(nodeTitleLower.begin(), nodeTitleLower.end(), nodeTitleLower.begin(), ::tolower);
        std::string partialTitleLower = partialTitle;
        std::transform(partialTitleLower.begin(), partialTitleLower.end(), partialTitleLower.begin(), ::tolower);

        if (nodeTitleLower.find(partialTitleLower) != std::string::npos) {
            results.push_back(node->data);
        }

        searchByPartialTitleRecursive(node->left, partialTitle, results);
        searchByPartialTitleRecursive(node->right, partialTitle, results);
    }

public:
    BinarySearchTree() : root(nullptr) {}
    ~BinarySearchTree() { clear(root); }

    void insert(const T& val) { root = insert(root, val); }
    std::vector<T> searchByPartialTitle(const std::string& partialTitle) const {
        std::vector<T> results;
        searchByPartialTitleRecursive(root, partialTitle, results);
        return results;
    }
    std::vector<T> getAllSongs() const {
        std::vector<T> results;
        inorderTraversal(root, results);
        return results;
    }
    bool isEmpty() const { return root == nullptr; }
};

// --- 4. Stack (for recently played history) ---
template <typename T>
class Stack {
private:
    std::vector<T> elements;

public:
    Stack() = default;

    void push(const T& item) { elements.push_back(item); }
    T pop() {
        if (isEmpty()) throw std::out_of_range("Stack is empty");
        T item = elements.back();
        elements.pop_back();
        return item;
    }
    T& top() {
        if (isEmpty()) throw std::out_of_range("Stack is empty");
        return elements.back();
    }
    bool isEmpty() const { return elements.empty(); }
    size_t size() const { return elements.size(); }
    void clear() { elements.clear(); }
};

// --- 5. Queue (for upcoming songs) ---
template <typename T>
class Queue {
private:
    std::deque<T> elements;

public:
    Queue() = default;

    void enqueue(const T& item) { elements.push_back(item); }
    T dequeue() {
        if (isEmpty()) throw std::out_of_range("Queue is empty");
        T item = elements.front();
        elements.pop_front();
        return item;
    }
    T& front() {
        if (isEmpty()) throw std::out_of_range("Queue is empty");
        return elements.front();
    }
    bool isEmpty() const { return elements.empty(); }
    size_t size() const { return elements.size(); }
    void clear() { elements.clear(); }
};

// --- 6. Playlist Class ---
class Playlist {
public:
    std::string name;
    DoublyLinkedList<Song> songsList;
    BinarySearchTree<Song> songsTree;

    Playlist(const std::string& n) : name(n) {}

    void addSong(const Song& song) {
        std::vector<Song> currentSongs = getAllSongs();
        bool alreadyExists = false;
        for (const auto& s : currentSongs) {
            if (s.filePath == song.filePath) {
                alreadyExists = true;
                break;
            }
        }
        if (alreadyExists) {
            std::cerr << "Song '" << song.title << "' already exists in playlist '" << name << "'." << std::endl;
            return;
        }
        songsList.add(song);
        songsTree.insert(song);
    }

    bool removeSong(const Song& song) { return songsList.remove(song); }
    std::vector<Song> searchSongs(const std::string& partialTitle) const {
        return songsTree.searchByPartialTitle(partialTitle);
    }
    std::vector<Song> getAllSongs() const {
        std::vector<Song> allSongs;
        Node<Song>* current = songsList.head;
        while (current) {
            allSongs.push_back(current->data);
            current = current->next;
        }
        return allSongs;
    }
    bool isEmpty() const { return songsList.size == 0; }
};

// --- 7. MusicPlayerApp Class (Main SFML Application) ---
class MusicPlayerApp {
public:
    sf::RenderWindow window;
    sf::Font font;
    sf::Music musicPlayer;

    sf::RectangleShape leftPanel;
    sf::RectangleShape rightPanel;
    sf::RectangleShape bottomPanel;

    sf::Text homeText;
    sf::Text playlistsHeader;
    std::vector<sf::Text> playlistsDisplayTexts;
    sf::RectangleShape newPlaylistInputRect;
    sf::Text newPlaylistInputText;
    std::string newPlaylistInputString;
    bool isCreatingPlaylist;
    sf::RectangleShape createPlaylistButton;
    sf::Text createPlaylistButtonText;

    sf::Text libraryHeader;
    sf::Text titleColumnHeader;
    sf::Text artistColumnHeader;
    std::vector<std::pair<sf::Text, sf::Text>> currentPlaylistSongDisplayTexts;
    sf::RectangleShape searchBarRectRight;
    sf::Text searchBarTextRight;
    std::string searchInputStringRight;
    bool isSearchingRight;

    sf::Text currentSongDisplayBottom;
    sf::RectangleShape progressBar;
    sf::CircleShape scrubberCircle;
    bool isScrubbing;
    sf::Text currentTimeText;
    sf::Text totalTimeText;

    sf::RectangleShape playButton;
    sf::Text playButtonText;
    sf::RectangleShape nextButton;
    sf::Text nextButtonText;
    sf::RectangleShape prevButton;
    sf::Text prevButtonText;
    sf::RectangleShape volumeUpButton;
    sf::Text volumeUpButtonText;
    sf::RectangleShape volumeDownButton;
    sf::Text volumeDownButtonText;
    sf::RectangleShape volumeBar;
    sf::RectangleShape volumeLevel;

    sf::RectangleShape promptBackground;
    sf::Text promptText;
    sf::Text promptInstructionText;
    std::string promptSelectedPlaylistName;
    bool showAddSongPrompt;
    int songToAddIndex;

    Playlist allSongsPlaylist;
    std::vector<Playlist> customPlaylists;
    Playlist* currentActivePlaylist;

    int currentSongIndex;
    bool isPlaying;

    Stack<Song> playHistory;
    Queue<Song> upcomingQueue;

    int playlistsScrollOffset;
    int currentPlaylistSongsScrollOffset;
    const int maxDisplayItems = 12;

    sf::Text messageText;
    sf::Clock messageTimer;
    const float messageDisplayDuration = 3.0f;

    MusicPlayerApp()
        : window(sf::VideoMode(1200, 800), "SFML Music Player", sf::Style::Close | sf::Style::Resize),
        allSongsPlaylist("All Songs"),
        currentActivePlaylist(&allSongsPlaylist),
        currentSongIndex(-1),
        isPlaying(false),
        isCreatingPlaylist(false),
        showAddSongPrompt(false),
        songToAddIndex(-1),
        playlistsScrollOffset(0),
        currentPlaylistSongsScrollOffset(0),
        isScrubbing(false),
        isSearchingRight(false) {
        window.setFramerateLimit(60);
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
            std::cerr << "Error loading font: arial.ttf" << std::endl;
        }

        setupUI();
        loadSongsFromAssets("C:\\Users\\pc\\source\\repos\\ConsoleApplication6\\assets");
        updatePlaylistsDisplay();
        updateCurrentPlaylistDisplay();

        messageText.setFont(font);
        messageText.setCharacterSize(18);
        messageText.setFillColor(sf::Color::Cyan);
        messageText.setPosition(20, 770);
        messageText.setString("");
    }

    void showMessage(const std::string& msg) {
        messageText.setString(msg);
        messageTimer.restart();
    }

    void setupUI() {
        leftPanel.setSize(sf::Vector2f(250, window.getSize().y));
        leftPanel.setPosition(0, 0);
        leftPanel.setFillColor(sf::Color(30, 30, 30));

        rightPanel.setSize(sf::Vector2f(window.getSize().x - 250, window.getSize().y - 120));
        rightPanel.setPosition(250, 0);
        rightPanel.setFillColor(sf::Color(18, 18, 18));

        bottomPanel.setSize(sf::Vector2f(window.getSize().x, 120));
        bottomPanel.setPosition(0, window.getSize().y - 120);
        bottomPanel.setFillColor(sf::Color(40, 40, 40));

        homeText.setFont(font);
        homeText.setString("Home");
        homeText.setCharacterSize(24);
        homeText.setFillColor(sf::Color::White);
        homeText.setPosition(20, 20);

        playlistsHeader.setFont(font);
        playlistsHeader.setString("Playlists");
        playlistsHeader.setCharacterSize(20);
        playlistsHeader.setFillColor(sf::Color::White);
        playlistsHeader.setPosition(20, 70);

        newPlaylistInputRect.setSize(sf::Vector2f(210, 30));
        newPlaylistInputRect.setPosition(20, window.getSize().y - 200);
        newPlaylistInputRect.setFillColor(sf::Color(50, 50, 50));
        newPlaylistInputRect.setOutlineThickness(1);
        newPlaylistInputRect.setOutlineColor(sf::Color(80, 80, 80));

        newPlaylistInputText.setFont(font);
        newPlaylistInputText.setCharacterSize(18);
        newPlaylistInputText.setFillColor(sf::Color(180, 180, 180));
        newPlaylistInputText.setPosition(newPlaylistInputRect.getPosition().x + 5, newPlaylistInputRect.getPosition().y + 5);
        newPlaylistInputText.setString("New playlist name...");

        createPlaylistButton.setSize(sf::Vector2f(210, 30));
        createPlaylistButton.setPosition(20, window.getSize().y - 160);
        createPlaylistButton.setFillColor(sf::Color(60, 60, 60));
        createPlaylistButton.setOutlineThickness(1);
        createPlaylistButton.setOutlineColor(sf::Color(100, 100, 100));

        createPlaylistButtonText.setFont(font);
        createPlaylistButtonText.setString("Create Playlist");
        createPlaylistButtonText.setCharacterSize(18);
        createPlaylistButtonText.setFillColor(sf::Color::White);
        sf::FloatRect createBtnTextBounds = createPlaylistButtonText.getLocalBounds();
        createPlaylistButtonText.setOrigin(createBtnTextBounds.left + createBtnTextBounds.width / 2.0f, createBtnTextBounds.top + createBtnTextBounds.height / 2.0f);
        createPlaylistButtonText.setPosition(createPlaylistButton.getPosition().x + createPlaylistButton.getSize().x / 2.0f,
            createPlaylistButton.getPosition().y + createPlaylistButton.getSize().y / 2.0f);

        libraryHeader.setFont(font);
        libraryHeader.setString("Library");
        libraryHeader.setCharacterSize(30);
        libraryHeader.setFillColor(sf::Color::White);
        libraryHeader.setPosition(250 + 20, 20);

        titleColumnHeader.setFont(font);
        titleColumnHeader.setString("Title");
        titleColumnHeader.setCharacterSize(20);
        titleColumnHeader.setFillColor(sf::Color(180, 180, 180));
        titleColumnHeader.setPosition(250 + 20, 80);

        artistColumnHeader.setFont(font);
        artistColumnHeader.setString("Artist");
        artistColumnHeader.setCharacterSize(20);
        artistColumnHeader.setFillColor(sf::Color(180, 180, 180));
        artistColumnHeader.setPosition(250 + 20 + 300, 80);

        searchBarRectRight.setSize(sf::Vector2f(250, 30));
        searchBarRectRight.setPosition(rightPanel.getPosition().x + rightPanel.getSize().x - 20 - 250, 30);
        searchBarRectRight.setFillColor(sf::Color(50, 50, 50));
        searchBarRectRight.setOutlineThickness(1);
        searchBarRectRight.setOutlineColor(sf::Color(80, 80, 80));

        searchBarTextRight.setFont(font);
        searchBarTextRight.setCharacterSize(18);
        searchBarTextRight.setFillColor(sf::Color(180, 180, 180));
        searchBarTextRight.setPosition(searchBarRectRight.getPosition().x + 5, searchBarRectRight.getPosition().y + 5);
        searchBarTextRight.setString("Search songs...");

        currentSongDisplayBottom.setFont(font);
        currentSongDisplayBottom.setCharacterSize(20);
        currentSongDisplayBottom.setFillColor(sf::Color::White);
        currentSongDisplayBottom.setPosition(20, bottomPanel.getPosition().y + 10);
        currentSongDisplayBottom.setString("No song playing");

        progressBar.setSize(sf::Vector2f(window.getSize().x - 40, 2));
        progressBar.setPosition(20, bottomPanel.getPosition().y + 40);
        progressBar.setFillColor(sf::Color(100, 100, 100));

        scrubberCircle.setRadius(7);
        scrubberCircle.setFillColor(sf::Color::Green);
        scrubberCircle.setOrigin(7, 7);
        scrubberCircle.setPosition(20, progressBar.getPosition().y);

        currentTimeText.setFont(font);
        currentTimeText.setCharacterSize(16);
        currentTimeText.setFillColor(sf::Color::White);
        currentTimeText.setPosition(20, bottomPanel.getPosition().y + 50);

        totalTimeText.setFont(font);
        totalTimeText.setCharacterSize(16);
        totalTimeText.setFillColor(sf::Color::White);
        totalTimeText.setPosition(progressBar.getPosition().x + progressBar.getSize().x - 50, bottomPanel.getPosition().y + 50);

        auto setupPlaybackButton = [&](sf::RectangleShape& shape, sf::Text& text, sf::Vector2f pos, sf::Vector2f size, const std::string& str, sf::Color fillColor = sf::Color(70, 70, 70)) {
            shape.setSize(size);
            shape.setPosition(pos);
            shape.setFillColor(fillColor);
            text.setFont(font);
            text.setString(str);
            text.setCharacterSize(24);
            text.setFillColor(sf::Color::White);
            sf::FloatRect textBounds = text.getLocalBounds();
            text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
            text.setPosition(pos.x + size.x / 2.0f, pos.y + size.y / 2.0f);
            };

        float controlButtonY = bottomPanel.getPosition().y + 70;
        float startX = (window.getSize().x / 2) - ((50 * 3) + (10 * 2)) / 2;

        setupPlaybackButton(prevButton, prevButtonText, sf::Vector2f(startX, controlButtonY), sf::Vector2f(50, 40), "|<<");
        setupPlaybackButton(playButton, playButtonText, sf::Vector2f(startX + 60, controlButtonY), sf::Vector2f(50, 40), "Play", sf::Color::Green);
        setupPlaybackButton(nextButton, nextButtonText, sf::Vector2f(startX + 120, controlButtonY), sf::Vector2f(50, 40), ">>|");

        float volumeControlX = window.getSize().x - 150;
        setupPlaybackButton(volumeDownButton, volumeDownButtonText, sf::Vector2f(volumeControlX, controlButtonY), sf::Vector2f(30, 30), "-", sf::Color(60, 60, 60));
        setupPlaybackButton(volumeUpButton, volumeUpButtonText, sf::Vector2f(volumeControlX + 110, controlButtonY), sf::Vector2f(30, 30), "+", sf::Color(60, 60, 60));

        volumeBar.setSize(sf::Vector2f(80, 5));
        volumeBar.setPosition(volumeControlX + 35, controlButtonY + 12.5f);
        volumeBar.setFillColor(sf::Color(100, 100, 100));

        volumeLevel.setSize(sf::Vector2f(musicPlayer.getVolume() / 100.0f * 80, 5));
        volumeLevel.setPosition(volumeControlX + 35, controlButtonY + 12.5f);
        volumeLevel.setFillColor(sf::Color::Green);

        promptBackground.setSize(sf::Vector2f(400, 300));
        promptBackground.setFillColor(sf::Color(50, 50, 50, 200));
        promptBackground.setOutlineThickness(2);
        promptBackground.setOutlineColor(sf::Color::White);
        promptBackground.setPosition(window.getSize().x / 2 - 200, window.getSize().y / 2 - 150);

        promptText.setFont(font);
        promptText.setCharacterSize(22);
        promptText.setFillColor(sf::Color::White);
        promptText.setPosition(promptBackground.getPosition().x + 20, promptBackground.getPosition().y + 20);
        promptText.setString("Add song to which playlist?");

        promptInstructionText.setFont(font);
        promptInstructionText.setCharacterSize(16);
        promptInstructionText.setFillColor(sf::Color::Yellow);
        promptInstructionText.setPosition(promptBackground.getPosition().x + 20, promptBackground.getPosition().y + 270);
        promptInstructionText.setString("Click on a playlist name or ESC to cancel");
    }

    void loadSongsFromAssets(const std::string& assetPath) {
        namespace fs = std::filesystem;
        if (!fs::exists(assetPath) || !fs::is_directory(assetPath)) {
            std::cerr << "Asset directory not found or is not a directory: " << assetPath << std::endl;
            showMessage("Error: Music directory not found.");
            return;
        }

        allSongsPlaylist.songsList.clear();
        allSongsPlaylist.songsTree = BinarySearchTree<Song>();

        for (const auto& entry : fs::directory_iterator(assetPath)) {
            if (entry.is_regular_file()) {
                std::string filePath = entry.path().string();
                std::string extension = entry.path().extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

                if (extension == ".ogg" || extension == ".wav" || extension == ".flac" || extension == ".mp3") {
                    std::string fileName = entry.path().filename().string();
                    std::string title = fileName;
                    std::string artist = "Unknown Artist";

                    size_t dashPos = fileName.find(" - ");
                    if (dashPos != std::string::npos) {
                        artist = fileName.substr(0, dashPos);
                        title = fileName.substr(dashPos + 3);
                    }
                    size_t dotPos = title.find_last_of('.');
                    if (dotPos != std::string::npos) {
                        title = title.substr(0, dotPos);
                    }
                    allSongsPlaylist.addSong(Song(filePath, title, artist));
                }
            }
        }
        showMessage("Loaded " + std::to_string(allSongsPlaylist.songsList.size) + " songs.");
    }

    void updatePlaylistsDisplay() {
        playlistsDisplayTexts.clear();

        sf::Text allSongsText;
        allSongsText.setFont(font);
        allSongsText.setCharacterSize(18);
        allSongsText.setFillColor(sf::Color::White);
        allSongsText.setString("All Songs");
        allSongsText.setPosition(20, playlistsHeader.getPosition().y + playlistsHeader.getCharacterSize() + 10);
        playlistsDisplayTexts.push_back(allSongsText);

        int displayCount = 1;
        for (int i = 0; i < customPlaylists.size() && displayCount < maxDisplayItems; ++i) {
            if (i < playlistsScrollOffset) continue;

            sf::Text playlistText;
            playlistText.setFont(font);
            playlistText.setCharacterSize(18);
            playlistText.setFillColor(sf::Color::White);
            playlistText.setString(customPlaylists[i].name);
            playlistText.setPosition(20, playlistsHeader.getPosition().y + playlistsHeader.getCharacterSize() + 10 + (displayCount * 25));
            playlistsDisplayTexts.push_back(playlistText);
            displayCount++;
        }
    }

    void updateCurrentPlaylistDisplay() {
        currentPlaylistSongDisplayTexts.clear();

        std::vector<Song> songsToDisplay = isSearchingRight && !searchInputStringRight.empty()
            ? currentActivePlaylist->searchSongs(searchInputStringRight)
            : currentActivePlaylist->getAllSongs();

        int displayCount = 0;
        for (int i = 0; i < songsToDisplay.size() && displayCount < maxDisplayItems; ++i) {
            if (i < currentPlaylistSongsScrollOffset) continue;

            sf::Text titleText(songsToDisplay[i].title, font, 18);
            titleText.setFillColor(sf::Color::White);
            titleText.setPosition(rightPanel.getPosition().x + 20, 110 + (displayCount * 25));

            sf::Text artistText(songsToDisplay[i].artist, font, 18);
            artistText.setFillColor(sf::Color::White);
            artistText.setPosition(rightPanel.getPosition().x + 20 + 300, 110 + (displayCount * 25));

            currentPlaylistSongDisplayTexts.push_back({ titleText, artistText });
            displayCount++;
        }
    }

    void playSong(int index) {
        if (!currentActivePlaylist || currentActivePlaylist->songsList.size == 0) {
            showMessage("No songs in current playlist.");
            return;
        }

        Song* songToPlay = currentActivePlaylist->songsList.get(index);
        if (songToPlay) {
            if (isPlaying && currentSongIndex != -1 && currentActivePlaylist->songsList.get(currentSongIndex)) {
                playHistory.push(*currentActivePlaylist->songsList.get(currentSongIndex));
            }

            if (!musicPlayer.openFromFile(songToPlay->filePath)) {
                showMessage("Error opening music file: " + songToPlay->filePath);
                return;
            }
            musicPlayer.play();
            isPlaying = true;
            currentSongIndex = index;
            playButtonText.setString("||");
            currentSongDisplayBottom.setString(songToPlay->title + " - " + songToPlay->artist);
            showMessage("Playing: " + songToPlay->title);

            upcomingQueue.clear();
            for (int i = index + 1; i < currentActivePlaylist->songsList.size; ++i) {
                if (currentActivePlaylist->songsList.get(i)) {
                    upcomingQueue.enqueue(*currentActivePlaylist->songsList.get(i));
                }
            }
        }
        else {
            showMessage("Invalid song index.");
        }
    }

    void playNextSong() {
        if (!currentActivePlaylist || currentActivePlaylist->songsList.size == 0) {
            showMessage("No songs to play next.");
            return;
        }

        if (currentSongIndex != -1 && currentActivePlaylist->songsList.get(currentSongIndex)) {
            playHistory.push(*currentActivePlaylist->songsList.get(currentSongIndex));
        }

        if (!upcomingQueue.isEmpty()) {
            Song nextSong = upcomingQueue.dequeue();
            int newIndex = -1;
            for (int i = 0; i < currentActivePlaylist->songsList.size; ++i) {
                if (currentActivePlaylist->songsList.get(i) && currentActivePlaylist->songsList.get(i)->filePath == nextSong.filePath) {
                    newIndex = i;
                    break;
                }
            }
            if (newIndex != -1) {
                playSong(newIndex);
            }
            else {
                showMessage("Could not find next song in playlist. Looping.");
                if (currentActivePlaylist->songsList.size > 0) playSong(0);
                else {
                    musicPlayer.stop();
                    isPlaying = false;
                    currentSongIndex = -1;
                    playButtonText.setString(">");
                    currentSongDisplayBottom.setString("No song playing");
                }
            }
        }
        else {
            if (currentActivePlaylist->songsList.size > 0) {
                playSong(0);
                showMessage("Looping playlist from start.");
            }
            else {
                musicPlayer.stop();
                isPlaying = false;
                currentSongIndex = -1;
                playButtonText.setString(">");
                currentSongDisplayBottom.setString("No song playing");
                showMessage("End of playlist.");
            }
        }
    }

    void playPreviousSong() {
        if (!currentActivePlaylist || currentActivePlaylist->songsList.size == 0) {
            showMessage("No songs to play previous.");
            return;
        }

        if (!playHistory.isEmpty()) {
            Song prevSong = playHistory.pop();
            int newIndex = -1;
            for (int i = 0; i < currentActivePlaylist->songsList.size; ++i) {
                if (currentActivePlaylist->songsList.get(i) && currentActivePlaylist->songsList.get(i)->filePath == prevSong.filePath) {
                    newIndex = i;
                    break;
                }
            }
            if (newIndex != -1) {
                if (!musicPlayer.openFromFile(prevSong.filePath)) {
                    showMessage("Error opening music file: " + prevSong.filePath);
                    return;
                }
                musicPlayer.play();
                isPlaying = true;
                currentSongIndex = newIndex;
                playButtonText.setString("||");
                currentSongDisplayBottom.setString(prevSong.title + " - " + prevSong.artist);
                showMessage("Playing previous: " + prevSong.title);

                upcomingQueue.clear();
                for (int i = newIndex + 1; i < currentActivePlaylist->songsList.size; ++i) {
                    if (currentActivePlaylist->songsList.get(i)) {
                        upcomingQueue.enqueue(*currentActivePlaylist->songsList.get(i));
                    }
                }
            }
            else {
                showMessage("Could not find previous song in playlist.");
            }
        }
        else if (currentSongIndex > 0) {
            playSong(currentSongIndex - 1);
        }
        else {
            showMessage("No previous songs in history or list.");
        }
    }

    void run() {
        while (window.isOpen()) {
            handleEvents();
            update();
            render();
        }
    }

    void handleEvents() {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            else if (event.type == sf::Event::MouseButtonPressed) {
                handleMouseClick(event.mouseButton);
            }
            else if (event.type == sf::Event::MouseButtonReleased) {
                if (event.mouseButton.button == sf::Mouse::Left) {
                    isScrubbing = false;
                }
            }
            else if (event.type == sf::Event::MouseMoved) {
                if (isScrubbing) {
                    handleScrubberMove(event.mouseMove.x);
                }
            }
            else if (event.type == sf::Event::TextEntered) {
                handleTextInput(event.text);
            }
            else if (event.type == sf::Event::MouseWheelScrolled) {
                handleMouseScroll(event.mouseWheelScroll);
            }
            else if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape && showAddSongPrompt) {
                    showAddSongPrompt = false;
                    showMessage("Add song cancelled.");
                }
                else if (event.key.code == sf::Keyboard::Enter) {
                    if (isCreatingPlaylist) {
                        if (!newPlaylistInputString.empty()) {
                            createPlaylist(newPlaylistInputString);
                            newPlaylistInputString = "";
                            newPlaylistInputText.setString("New playlist name...");
                            isCreatingPlaylist = false;
                        }
                        else {
                            showMessage("Playlist name cannot be empty.");
                        }
                    }
                    else if (isSearchingRight) {
                        // No specific action needed as search results update live
                    }
                }
                else if (musicPlayer.getStatus() != sf::Music::Stopped) {
                    if (event.key.code == sf::Keyboard::Right) {
                        sf::Time newOffset = musicPlayer.getPlayingOffset() + sf::seconds(5);
                        newOffset = std::min(newOffset, musicPlayer.getDuration());
                        musicPlayer.setPlayingOffset(newOffset);
                        showMessage("Seeked forward 5s. Current: " + formatTime(newOffset));
                    }
                    else if (event.key.code == sf::Keyboard::Left) {
                        sf::Time newOffset = musicPlayer.getPlayingOffset() - sf::seconds(5);
                        newOffset = std::max(newOffset, sf::Time::Zero);
                        musicPlayer.setPlayingOffset(newOffset);
                        showMessage("Seeked backward 5s. Current: " + formatTime(newOffset));
                    }
                    else if (event.key.code == sf::Keyboard::Up) {
                        float volume = musicPlayer.getVolume();
                        if (volume < 100) {
                            musicPlayer.setVolume(std::min(100.0f, volume + 5.0f));
                            volumeLevel.setSize(sf::Vector2f(musicPlayer.getVolume() / 100.0f * 80, 5));
                            showMessage("Volume: " + std::to_string(static_cast<int>(musicPlayer.getVolume())));
                        }
                    }
                    else if (event.key.code == sf::Keyboard::Down) {
                        float volume = musicPlayer.getVolume();
                        if (volume > 0) {
                            musicPlayer.setVolume(std::max(0.0f, volume - 5.0f));
                            volumeLevel.setSize(sf::Vector2f(musicPlayer.getVolume() / 100.0f * 80, 5));
                            showMessage("Volume: " + std::to_string(static_cast<int>(musicPlayer.getVolume())));
                        }
                    }
                }
            }
        }
    }

    void handleMouseClick(const sf::Event::MouseButtonEvent& mouse) {
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Vector2i(mouse.x, mouse.y));

        if (showAddSongPrompt) {
            float startY = promptBackground.getPosition().y + 50;
            for (int i = 0; i < customPlaylists.size(); ++i) {
                sf::FloatRect textBounds(promptBackground.getPosition().x + 20, startY + (i * 25), 360, 20);
                if (textBounds.contains(mousePos)) {
                    addSongToCustomPlaylist(songToAddIndex, customPlaylists[i]);
                    showAddSongPrompt = false;
                    break;
                }
            }
            return;
        }

        if (playButton.getGlobalBounds().contains(mousePos)) {
            if (isPlaying) {
                musicPlayer.pause();
                isPlaying = false;
                playButtonText.setString(">");
                showMessage("Music Paused.");
            }
            else {
                if (currentSongIndex != -1) {
                    musicPlayer.play();
                    isPlaying = true;
                    playButtonText.setString("||");
                    showMessage("Music Resumed.");
                }
                else if (currentActivePlaylist->songsList.size > 0) {
                    playSong(0);
                }
                else {
                    showMessage("No songs to play.");
                }
            }
        }
        else if (nextButton.getGlobalBounds().contains(mousePos)) {
            playNextSong();
        }
        else if (prevButton.getGlobalBounds().contains(mousePos)) {
            playPreviousSong();
        }
        else if (volumeUpButton.getGlobalBounds().contains(mousePos)) {
            float volume = musicPlayer.getVolume();
            if (volume < 100) musicPlayer.setVolume(volume + 5);
            volumeLevel.setSize(sf::Vector2f(musicPlayer.getVolume() / 100.0f * 80, 5));
            showMessage("Volume: " + std::to_string(static_cast<int>(musicPlayer.getVolume())));
        }
        else if (volumeDownButton.getGlobalBounds().contains(mousePos)) {
            float volume = musicPlayer.getVolume();
            if (volume > 0) musicPlayer.setVolume(volume - 5);
            volumeLevel.setSize(sf::Vector2f(musicPlayer.getVolume() / 100.0f * 80, 5));
            showMessage("Volume: " + std::to_string(static_cast<int>(musicPlayer.getVolume())));
        }
        else if (progressBar.getGlobalBounds().contains(mousePos) && mouse.button == sf::Mouse::Left) {
            isScrubbing = true;
            handleScrubberMove(mouse.x);
        }
        else if (newPlaylistInputRect.getGlobalBounds().contains(mousePos)) {
            isCreatingPlaylist = true;
            newPlaylistInputText.setString(newPlaylistInputString + "_");
            isSearchingRight = false;
            searchBarTextRight.setString("Search songs...");
        }
        else if (createPlaylistButton.getGlobalBounds().contains(mousePos)) {
            if (!newPlaylistInputString.empty()) {
                createPlaylist(newPlaylistInputString);
                newPlaylistInputString = "";
                newPlaylistInputText.setString("New playlist name...");
                isCreatingPlaylist = false;
            }
            else {
                showMessage("Playlist name cannot be empty.");
            }
        }
        else if (searchBarRectRight.getGlobalBounds().contains(mousePos)) {
            isSearchingRight = true;
            searchBarTextRight.setString(searchInputStringRight + "_");
            isCreatingPlaylist = false;
        }
        else {
            isCreatingPlaylist = false;
            if (newPlaylistInputString.empty()) newPlaylistInputText.setString("New playlist name...");
            else newPlaylistInputText.setString(newPlaylistInputString);

            isSearchingRight = false;
            if (searchInputStringRight.empty()) searchBarTextRight.setString("Search songs...");
            else searchBarTextRight.setString(searchInputStringRight);

            if (!playlistsDisplayTexts.empty() && playlistsDisplayTexts[0].getGlobalBounds().contains(mousePos)) {
                currentActivePlaylist = &this->allSongsPlaylist;
                updateCurrentPlaylistDisplay();
                showMessage("Active playlist set to: All Songs");
            }
            else {
                for (size_t i = 1; i < playlistsDisplayTexts.size(); ++i) {
                    if (playlistsDisplayTexts[i].getGlobalBounds().contains(mousePos)) {
                        int customPlaylistIndex = (playlistsScrollOffset + i) - 1;
                        if (customPlaylistIndex >= 0 && customPlaylistIndex < customPlaylists.size()) {
                            currentActivePlaylist = &customPlaylists[customPlaylistIndex];
                            updateCurrentPlaylistDisplay();
                            showMessage("Active playlist set to: " + customPlaylists[customPlaylistIndex].name);
                        }
                        break;
                    }
                }
            }

            std::vector<Song> songsInCurrent = isSearchingRight ? currentActivePlaylist->searchSongs(searchInputStringRight) : currentActivePlaylist->getAllSongs();
            for (size_t i = 0; i < currentPlaylistSongDisplayTexts.size(); ++i) {
                if (currentPlaylistSongDisplayTexts[i].first.getGlobalBounds().contains(mousePos) ||
                    currentPlaylistSongDisplayTexts[i].second.getGlobalBounds().contains(mousePos)) {
                    int actualSongIndexInDisplay = currentPlaylistSongsScrollOffset + i;
                    if (actualSongIndexInDisplay < songsInCurrent.size()) {
                        int allSongsOriginalIndex = -1;
                        for (int j = 0; j < allSongsPlaylist.songsList.size; ++j) {
                            if (allSongsPlaylist.songsList.get(j) && allSongsPlaylist.songsList.get(j)->filePath == songsInCurrent[actualSongIndexInDisplay].filePath) {
                                allSongsOriginalIndex = j;
                                break;
                            }
                        }

                        if (mouse.button == sf::Mouse::Left) {
                            playSong(actualSongIndexInDisplay);
                        }
                        else if (mouse.button == sf::Mouse::Right && allSongsOriginalIndex != -1) {
                            showAddSongToPlaylistPrompt(allSongsOriginalIndex);
                        }
                        else if (mouse.button == sf::Mouse::Right && allSongsOriginalIndex == -1) {
                            showMessage("Can only add songs from 'All Songs' library to custom playlists.");
                        }
                    }
                    break;
                }
            }
        }
    }

    void handleScrubberMove(int mouseX) {
        if (!isScrubbing || musicPlayer.getStatus() == sf::Music::Stopped) return;

        float progressBarStartX = progressBar.getPosition().x;
        float progressBarWidth = progressBar.getSize().x;
        float clickX = mouseX;

        clickX = std::max(progressBarStartX, clickX);
        clickX = std::min(progressBarStartX + progressBarWidth, clickX);

        float normalizedPosition = (clickX - progressBarStartX) / progressBarWidth;
        sf::Time newOffset = musicPlayer.getDuration() * normalizedPosition;
        musicPlayer.setPlayingOffset(newOffset);
    }

    void handleTextInput(const sf::Event::TextEvent& textEvent) {
        if (isSearchingRight) {
            if (textEvent.unicode == '\b') {
                if (!searchInputStringRight.empty()) searchInputStringRight.pop_back();
            }
            else if (textEvent.unicode < 128 && textEvent.unicode != '\n' && textEvent.unicode != '\r') {
                searchInputStringRight += static_cast<char>(textEvent.unicode);
            }
            searchBarTextRight.setString(searchInputStringRight + "_");
            updateCurrentPlaylistDisplay();
        }
        else if (isCreatingPlaylist) {
            if (textEvent.unicode == '\b') {
                if (!newPlaylistInputString.empty()) newPlaylistInputString.pop_back();
            }
            else if (textEvent.unicode < 128 && textEvent.unicode != '\n' && textEvent.unicode != '\r') {
                newPlaylistInputString += static_cast<char>(textEvent.unicode);
            }
            newPlaylistInputText.setString(newPlaylistInputString + "_");
        }
    }

    void handleMouseScroll(const sf::Event::MouseWheelScrollEvent& scroll) {
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Vector2i(scroll.x, scroll.y));

        sf::FloatRect playlistsListArea(0, playlistsHeader.getPosition().y + playlistsHeader.getCharacterSize() + 10, 250, leftPanel.getSize().y - (playlistsHeader.getPosition().y + playlistsHeader.getCharacterSize() + 10) - 200);
        sf::FloatRect songsListArea(rightPanel.getPosition().x, 110, rightPanel.getSize().x, rightPanel.getSize().y - 110);

        if (playlistsListArea.contains(mousePos)) {
            int totalScrollablePlaylists = customPlaylists.size();
            if (scroll.delta < 0) {
                if (playlistsScrollOffset + maxDisplayItems - 1 < totalScrollablePlaylists) playlistsScrollOffset++;
            }
            else {
                if (playlistsScrollOffset > 0) playlistsScrollOffset--;
            }
            updatePlaylistsDisplay();
        }
        else if (songsListArea.contains(mousePos)) {
            int totalSongs = isSearchingRight ? currentActivePlaylist->searchSongs(searchInputStringRight).size() : currentActivePlaylist->songsList.size;
            if (scroll.delta < 0) {
                if (currentPlaylistSongsScrollOffset + maxDisplayItems < totalSongs) currentPlaylistSongsScrollOffset++;
            }
            else {
                if (currentPlaylistSongsScrollOffset > 0) currentPlaylistSongsScrollOffset--;
            }
            updateCurrentPlaylistDisplay();
        }
    }

    void createPlaylist(const std::string& name) {
        if (name.empty()) {
            showMessage("Playlist name cannot be empty.");
            return;
        }
        for (const auto& pl : customPlaylists) {
            if (pl.name == name) {
                showMessage("Playlist '" + name + "' already exists.");
                return;
            }
        }
        customPlaylists.emplace_back(name);
        updatePlaylistsDisplay();
        showMessage("Playlist '" + name + "' created.");
    }

    void showAddSongToPlaylistPrompt(int songIdx) {
        songToAddIndex = songIdx;
        showAddSongPrompt = true;
        promptSelectedPlaylistName = "";
    }

    void addSongToCustomPlaylist(int allSongsIndex, Playlist& targetPlaylist) {
        Song* songToAdd = allSongsPlaylist.songsList.get(allSongsIndex);
        if (songToAdd) {
            bool alreadyExists = false;
            for (const auto& s : targetPlaylist.getAllSongs()) {
                if (s.filePath == songToAdd->filePath) {
                    alreadyExists = true;
                    break;
                }
            }
            if (!alreadyExists) {
                targetPlaylist.addSong(*songToAdd);
                showMessage("Song '" + songToAdd->title + "' added to '" + targetPlaylist.name + "'.");
                if (currentActivePlaylist == &targetPlaylist) {
                    updateCurrentPlaylistDisplay();
                }
            }
            else {
                showMessage("Song '" + songToAdd->title + "' is already in '" + targetPlaylist.name + "'.");
            }
        }
        else {
            showMessage("Error: Could not add song. Invalid index.");
        }
    }



    void update() {
        if (isPlaying && musicPlayer.getStatus() == sf::Music::Stopped) {
            playNextSong();
        }

        if (musicPlayer.getStatus() == sf::Music::Playing || musicPlayer.getStatus() == sf::Music::Paused) {
            sf::Time elapsed = musicPlayer.getPlayingOffset();
            sf::Time total = musicPlayer.getDuration();
            currentTimeText.setString(formatTime(elapsed));
            totalTimeText.setString(formatTime(total));

            if (!isScrubbing) {
                float progressRatio = (total != sf::Time::Zero) ? (elapsed.asSeconds() / total.asSeconds()) : 0.0f;
                float newScrubberX = progressBar.getPosition().x + (progressBar.getSize().x * progressRatio);
                scrubberCircle.setPosition(newScrubberX, progressBar.getPosition().y);
            }
        }
        else {
            currentTimeText.setString("00:00");
            totalTimeText.setString("00:00");
            scrubberCircle.setPosition(progressBar.getPosition().x, progressBar.getPosition().y);
        }

        if (messageTimer.getElapsedTime().asSeconds() > messageDisplayDuration) {
            messageText.setString("");
        }

        if (!isSearchingRight && searchInputStringRight.empty()) {
            searchBarTextRight.setString("Search songs...");
        }
        else if (!isSearchingRight) {
            searchBarTextRight.setString(searchInputStringRight);
        }

        if (!isCreatingPlaylist && newPlaylistInputString.empty()) {
            newPlaylistInputText.setString("New playlist name...");
        }
        else if (!isCreatingPlaylist) {
            newPlaylistInputText.setString(newPlaylistInputString);
        }
    }

    void render() {
        window.clear(sf::Color(10, 10, 10));

        window.draw(leftPanel);
        window.draw(rightPanel);
        window.draw(bottomPanel);

        window.draw(homeText);
        window.draw(playlistsHeader);
        for (const auto& text : playlistsDisplayTexts) {
            window.draw(text);
        }
        window.draw(newPlaylistInputRect);
        window.draw(newPlaylistInputText);
        window.draw(createPlaylistButton);
        window.draw(createPlaylistButtonText);

        window.draw(libraryHeader);
        window.draw(titleColumnHeader);
        window.draw(artistColumnHeader);
        for (const auto& pair : currentPlaylistSongDisplayTexts) {
            window.draw(pair.first);
            window.draw(pair.second);
        }
        window.draw(searchBarRectRight);
        window.draw(searchBarTextRight);

        window.draw(currentSongDisplayBottom);
        window.draw(progressBar);
        window.draw(scrubberCircle);
        window.draw(currentTimeText);
        window.draw(totalTimeText);

        window.draw(prevButton);
        window.draw(prevButtonText);
        window.draw(playButton);
        window.draw(playButtonText);
        window.draw(nextButton);
        window.draw(nextButtonText);

        window.draw(volumeDownButton);
        window.draw(volumeDownButtonText);
        window.draw(volumeUpButton);
        window.draw(volumeUpButtonText);
        window.draw(volumeBar);
        window.draw(volumeLevel);

        if (showAddSongPrompt) {
            window.draw(promptBackground);
            window.draw(promptText);
            float currentY = promptBackground.getPosition().y + 50;
            for (const auto& pl : customPlaylists) {
                sf::Text playlistOption(pl.name, font, 18);
                playlistOption.setFillColor(sf::Color::White);
                playlistOption.setString("- " + pl.name);
                playlistOption.setPosition(promptBackground.getPosition().x + 20, currentY);
                window.draw(playlistOption);
                currentY += 25;
            }
            window.draw(promptInstructionText);
        }

        window.draw(messageText);
        window.display();
    }

    std::string formatTime(sf::Time time) {
        int minutes = static_cast<int>(time.asSeconds()) / 60;
        int seconds = static_cast<int>(time.asSeconds()) % 60;
        char buffer[6];
        sprintf_s(buffer, sizeof(buffer), "%02d:%02d", minutes, seconds);
        return buffer;
    }
};
int main() {
    MusicPlayerApp app;
    app.run();
    return 0;
}
