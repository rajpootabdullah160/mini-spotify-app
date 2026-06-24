#pragma once
#include <SFML/Audio.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>
#include <deque>
#include <fstream>
#include <sstream>
#include <cctype>

// =============================================================================
//  music_player_logic.h
// -----------------------------------------------------------------------------
//  This layer owns ALL state and rules (the "model/controller"). The GUI never
//  touches files, the audio device, or the data structures directly -- it only
//  calls methods here and reads back getters. That clean boundary is unchanged
//  from your original design (which was good); what changed is:
//
//  1. CRASH FIX: the linked list and BST now have proper copy/move semantics
//     (the "rule of five"). Previously a User -- which owns playlists made of
//     raw-pointer linked lists -- could be copied (e.g. when stored in the BST
//     or returned from getAllItems()). The shallow copy meant two objects owned
//     the same nodes, leading to double-free crashes on destruction. That's
//     almost certainly why the old BST::clear() had debug logging bolted on.
//
//  2. CLEANER PLAYBACK MODEL: browsing a playlist no longer stops the music.
//     We separate the *viewed* playlist (what's on screen) from the *playback
//     context* (what's actually playing) -- exactly how real players behave.
//
//  3. BUG FIXES: previous-track navigation, end-of-track auto-advance, and the
//     hard-coded music-scan path are all corrected (see the .cpp comments).
// =============================================================================

// Insecure demo-only password "hash". Kept byte-for-byte identical to the
// original so existing accounts in users.txt still log in. NOT real crypto --
// in production use a vetted KDF (bcrypt/argon2). Documented, not pretended.
std::string simpleHash(const std::string& input);

// ----------------------------------------------------------------------------
// 1. Song
// ----------------------------------------------------------------------------
class Song {
public:
    std::string filePath;
    std::string title;
    std::string artist;
    sf::Time    duration;

    Song(const std::string& path = "", const std::string& name = "",
         const std::string& art = "Unknown Artist", sf::Time dur = sf::Time::Zero);

    bool operator<(const Song& o) const;  // ordered by title (for the BST)
    bool operator>(const Song& o) const;
    bool operator==(const Song& o) const; // identity == same file path
    bool operator!=(const Song& o) const;
};

// ----------------------------------------------------------------------------
// 2. Doubly Linked List  (preserves insertion order of songs in a playlist)
//    Now copy/move-safe.
// ----------------------------------------------------------------------------
template <typename T>
class Node {
public:
    T data; Node<T>* next; Node<T>* prev;
    Node(const T& val) : data(val), next(nullptr), prev(nullptr) {}
};

template <typename T>
class DoublyLinkedList {
public:
    Node<T>* head; Node<T>* tail; int size;

    DoublyLinkedList() : head(nullptr), tail(nullptr), size(0) {}
    ~DoublyLinkedList() { clear(); }

    // ---- rule of five: deep copy / move (THE crash fix) -------------------
    DoublyLinkedList(const DoublyLinkedList& o) : head(nullptr), tail(nullptr), size(0) {
        for (Node<T>* c = o.head; c; c = c->next) add(c->data);
    }
    DoublyLinkedList& operator=(const DoublyLinkedList& o) {
        if (this != &o) { clear(); for (Node<T>* c = o.head; c; c = c->next) add(c->data); }
        return *this;
    }
    DoublyLinkedList(DoublyLinkedList&& o) noexcept
        : head(o.head), tail(o.tail), size(o.size) { o.head = o.tail = nullptr; o.size = 0; }
    DoublyLinkedList& operator=(DoublyLinkedList&& o) noexcept {
        if (this != &o) { clear(); head = o.head; tail = o.tail; size = o.size;
                          o.head = o.tail = nullptr; o.size = 0; }
        return *this;
    }

    void add(const T& val);
    bool remove(const T& val);
    T* get(int index);
    const T* get(int index) const;
    void clear();
};

// ----------------------------------------------------------------------------
// 3. Binary Search Tree  (fast title search for songs; user lookup by name)
//    Now copy/move-safe.
// ----------------------------------------------------------------------------
template <typename T>
class TreeNode {
public:
    T data; TreeNode<T>* left; TreeNode<T>* right;
    TreeNode(const T& val) : data(val), left(nullptr), right(nullptr) {}
};

template <typename T>
class BinarySearchTree {
private:
    TreeNode<T>* root;
    TreeNode<T>* insert(TreeNode<T>* node, const T& val);
    void inorderTraversal(TreeNode<T>* node, std::vector<T>& result) const;
    void clear(TreeNode<T>* node);
    void searchByPartialTitleRecursive(TreeNode<T>* node, const std::string& q, std::vector<T>& r) const;
    TreeNode<T>* searchRecursive(TreeNode<T>* node, const T& val) const;
    TreeNode<T>* clone(TreeNode<T>* node) const; // deep-copy helper

public:
    BinarySearchTree() : root(nullptr) {}
    ~BinarySearchTree() { clear(root); }

    // ---- rule of five -----------------------------------------------------
    BinarySearchTree(const BinarySearchTree& o) : root(clone(o.root)) {}
    BinarySearchTree& operator=(const BinarySearchTree& o) {
        if (this != &o) { clear(root); root = clone(o.root); } return *this;
    }
    BinarySearchTree(BinarySearchTree&& o) noexcept : root(o.root) { o.root = nullptr; }
    BinarySearchTree& operator=(BinarySearchTree&& o) noexcept {
        if (this != &o) { clear(root); root = o.root; o.root = nullptr; } return *this;
    }

    void insert(const T& val);
    std::vector<T> searchByPartialTitle(const std::string& q) const; // Song titles
    std::vector<T> getAllSongs() const;   // inorder (alphabetical)
    const T* search(const T& val) const;
    T* search(const T& val);
    std::vector<T> getAllItems() const;
    bool isEmpty() const;
};

// ----------------------------------------------------------------------------
// 4. Stack (recently-played history, for "previous track")
// ----------------------------------------------------------------------------
template <typename T>
class Stack {
private:
    std::vector<T> elements;
public:
    void push(const T& item) { elements.push_back(item); }
    T pop() { T v = elements.back(); elements.pop_back(); return v; }
    T& top() { return elements.back(); }
    const T& top() const { return elements.back(); }
    bool isEmpty() const { return elements.empty(); }
    size_t size() const { return elements.size(); }
    void clear() { elements.clear(); }
};

// ----------------------------------------------------------------------------
// 5. Playlist
// ----------------------------------------------------------------------------
class Playlist {
public:
    std::string name;
    DoublyLinkedList<Song> songsList; // ordered (for play order)
    BinarySearchTree<Song> songsTree; // searchable (for the search box)

    Playlist(const std::string& n = "");
    void addSong(const Song& song);
    bool removeSong(const Song& song);
    std::vector<Song> searchSongs(const std::string& partialTitle) const;
    std::vector<Song> getAllSongs() const;
    bool isEmpty() const;
};

// ----------------------------------------------------------------------------
// 6. User
// ----------------------------------------------------------------------------
struct User {
    std::string username;
    std::string hashedPassword;
    std::vector<Playlist> playlists;

    User(const std::string& user = "", const std::string& passHash = "");
    bool operator<(const User& o) const { return username < o.username; }
    bool operator>(const User& o) const { return username > o.username; }
    bool operator==(const User& o) const { return username == o.username; }
};

// ----------------------------------------------------------------------------
// App-level enums
// ----------------------------------------------------------------------------
enum class AppState { Login, Signup, MainApp };
enum class ViewMode { AllSongs, Queue, Custom };

// ----------------------------------------------------------------------------
//  MusicPlayerLogic
// ----------------------------------------------------------------------------
class MusicPlayerLogic {
private:
    sf::Music musicPlayer;
    sf::Clock messageTimer;
    const float messageDisplayDuration = 3.0f;
    std::string currentMessage;

    AppState currentAppState;
    BinarySearchTree<User> usersTree;
    std::string currentUser;

    Playlist allSongs;                  // global library ("All Songs")

    // ---- view vs playback separation (UX improvement) ---------------------
    ViewMode    viewMode;               // what the right panel is showing
    std::string viewedName;             // label for the viewed list

    std::vector<Song> playbackContext;  // the list we're actually playing from
    int               playbackIndex;    // position within that context

    std::deque<Song>  upcomingQueue;    // explicit "play next" queue
    Stack<Song>       history;          // for previous-track

    // now-playing snapshot (so the GUI can highlight the current row + show it
    // in the player bar without re-deriving it every frame)
    Song nowPlaying;
    bool hasNow;
    bool isPlaying;
    float currentVolume;                // persists across track changes

    // ---- internals --------------------------------------------------------
    void playSong(const Song& song, bool recordHistory);
    void scanMusicDirectory();
    void loadUsers();
    void saveUsers();
    void loadUserPlaylists(const std::string& username);
    void saveUserPlaylists(const std::string& username);
    User* getMutableUser(const std::string& username);

public:
    MusicPlayerLogic();
    ~MusicPlayerLogic();

    // ---- state ------------------------------------------------------------
    AppState getAppState() const { return currentAppState; }
    void setAppState(AppState s) { currentAppState = s; }
    std::string getCurrentUser() const { return currentUser; }

    // ---- auth -------------------------------------------------------------
    void attemptLogin(const std::string& user, const std::string& pass);
    void attemptSignup(const std::string& user, const std::string& pass, const std::string& confirm);
    void logout();

    // ---- library / views --------------------------------------------------
    const Playlist& getAllSongs() const { return allSongs; }
    const std::vector<Playlist>& getUserPlaylists() const;
    void createPlaylist(const std::string& name);
    void selectView(const std::string& name);   // does NOT interrupt playback
    std::string getViewedTitle() const { return viewedName; }
    bool isViewingQueue() const { return viewMode == ViewMode::Queue; }
    ViewMode getViewMode() const { return viewMode; }
    std::vector<Song> getDisplaySongs(const std::string& query) const;

    // ---- playback ---------------------------------------------------------
    void playFromDisplay(int displayIndex, const std::string& query);
    void togglePlayPause();
    void playNext();
    void playPrev();
    void seek(float secondsDelta);
    void setOffsetNormalized(float n);  // progress-bar scrub
    void adjustVolume(int delta);
    void setVolumeNormalized(float n);  // volume-bar drag

    // ---- queue / add ------------------------------------------------------
    void addToQueue(const Song& s);
    void addToPlaylist(const Song& s, const std::string& playlistName);
    const std::deque<Song>& getQueue() const { return upcomingQueue; }
    size_t getQueueSize() const { return upcomingQueue.size(); }

    // ---- now-playing getters ---------------------------------------------
    bool hasNowPlaying() const { return hasNow; }
    std::string getNowTitle() const { return hasNow ? nowPlaying.title : ""; }
    std::string getNowArtist() const { return hasNow ? nowPlaying.artist : ""; }
    std::string getNowPath() const { return hasNow ? nowPlaying.filePath : ""; }
    bool getIsPlaying() const { return isPlaying; }
    sf::Time getOffset() const { return musicPlayer.getPlayingOffset(); }
    sf::Time getDuration() const { return musicPlayer.getDuration(); }
    float getVolume() const { return currentVolume; }

    // ---- transient toast messages ----------------------------------------
    void showMessage(const std::string& msg);
    std::string getMessage() const { return currentMessage; }
    float getMessageAge() const { return messageTimer.getElapsedTime().asSeconds(); }
    float getMessageDuration() const { return messageDisplayDuration; }

    // ---- per-frame tick (end-of-track detection) -------------------------
    void update();
};
