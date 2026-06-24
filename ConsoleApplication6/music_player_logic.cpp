#include "music_player_logic.h"
#include <iomanip> // std::quoted

// =============================================================================
//  music_player_logic.cpp
// =============================================================================

// ---- demo hash (UNCHANGED for backward compatibility with users.txt) --------
std::string simpleHash(const std::string& input) {
    std::string hashed;
    for (char c : input)
        hashed += std::to_string(static_cast<int>(c) * 7 % 100);
    return hashed;
}

// small helper: lowercase copy (used for case-insensitive search)
static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

// ----------------------------------------------------------------------------
//  Song
// ----------------------------------------------------------------------------
Song::Song(const std::string& path, const std::string& name, const std::string& art, sf::Time dur)
    : filePath(path), title(name), artist(art), duration(dur) {}

bool Song::operator<(const Song& o) const { return title < o.title; }
bool Song::operator>(const Song& o) const { return title > o.title; }
bool Song::operator==(const Song& o) const { return filePath == o.filePath; }
bool Song::operator!=(const Song& o) const { return !(*this == o); }

// ----------------------------------------------------------------------------
//  DoublyLinkedList
// ----------------------------------------------------------------------------
template <typename T>
void DoublyLinkedList<T>::add(const T& val) {
    Node<T>* n = new Node<T>(val);
    if (!head) { head = tail = n; }
    else { tail->next = n; n->prev = tail; tail = n; }
    ++size;
}

template <typename T>
bool DoublyLinkedList<T>::remove(const T& val) {
    for (Node<T>* cur = head; cur; cur = cur->next) {
        if (cur->data == val) {
            if (cur->prev) cur->prev->next = cur->next; else head = cur->next;
            if (cur->next) cur->next->prev = cur->prev; else tail = cur->prev;
            delete cur; --size; return true;
        }
    }
    return false;
}

template <typename T>
T* DoublyLinkedList<T>::get(int index) {
    if (index < 0 || index >= size) return nullptr;
    Node<T>* cur = head;
    for (int i = 0; i < index; ++i) cur = cur->next;
    return &cur->data;
}

template <typename T>
const T* DoublyLinkedList<T>::get(int index) const {
    if (index < 0 || index >= size) return nullptr;
    Node<T>* cur = head;
    for (int i = 0; i < index; ++i) cur = cur->next;
    return &cur->data;
}

template <typename T>
void DoublyLinkedList<T>::clear() {
    Node<T>* cur = head;
    while (cur) { Node<T>* nxt = cur->next; delete cur; cur = nxt; }
    head = tail = nullptr; size = 0;
}

// ----------------------------------------------------------------------------
//  BinarySearchTree
// ----------------------------------------------------------------------------
template <typename T>
TreeNode<T>* BinarySearchTree<T>::insert(TreeNode<T>* node, const T& val) {
    if (!node) return new TreeNode<T>(val);
    if (val < node->data)      node->left  = insert(node->left, val);
    else if (val > node->data) node->right = insert(node->right, val);
    return node; // equal -> duplicate, ignored
}

template <typename T>
void BinarySearchTree<T>::insert(const T& val) { root = insert(root, val); }

template <typename T>
void BinarySearchTree<T>::inorderTraversal(TreeNode<T>* node, std::vector<T>& result) const {
    if (!node) return;
    inorderTraversal(node->left, result);
    result.push_back(node->data);
    inorderTraversal(node->right, result);
}

template <typename T>
void BinarySearchTree<T>::clear(TreeNode<T>* node) {
    // Clean recursive free -- the noisy std::cout logging from the original
    // (added while chasing the double-free) is gone now that copies are deep.
    if (!node) return;
    clear(node->left);
    clear(node->right);
    delete node;
}

template <typename T>
TreeNode<T>* BinarySearchTree<T>::clone(TreeNode<T>* node) const {
    if (!node) return nullptr;
    TreeNode<T>* c = new TreeNode<T>(node->data);
    c->left  = clone(node->left);
    c->right = clone(node->right);
    return c;
}

template <typename T>
void BinarySearchTree<T>::searchByPartialTitleRecursive(TreeNode<T>* node,
        const std::string& q, std::vector<T>& results) const {
    if (!node) return;
    if constexpr (std::is_same_v<T, Song>) {
        if (toLower(node->data.title).find(toLower(q)) != std::string::npos)
            results.push_back(node->data);
    }
    searchByPartialTitleRecursive(node->left, q, results);
    searchByPartialTitleRecursive(node->right, q, results);
}

template <typename T>
TreeNode<T>* BinarySearchTree<T>::searchRecursive(TreeNode<T>* node, const T& val) const {
    if (!node || val == node->data) return node;
    return (val < node->data) ? searchRecursive(node->left, val)
                              : searchRecursive(node->right, val);
}

template <typename T>
const T* BinarySearchTree<T>::search(const T& val) const {
    TreeNode<T>* r = searchRecursive(root, val);
    return r ? &r->data : nullptr;
}
template <typename T>
T* BinarySearchTree<T>::search(const T& val) {
    TreeNode<T>* r = searchRecursive(root, val);
    return r ? &r->data : nullptr;
}

template <typename T>
std::vector<T> BinarySearchTree<T>::searchByPartialTitle(const std::string& q) const {
    std::vector<T> r; searchByPartialTitleRecursive(root, q, r); return r;
}
template <typename T>
std::vector<T> BinarySearchTree<T>::getAllSongs() const {
    std::vector<T> r; inorderTraversal(root, r); return r;
}
template <typename T>
std::vector<T> BinarySearchTree<T>::getAllItems() const {
    std::vector<T> r; inorderTraversal(root, r); return r;
}
template <typename T>
bool BinarySearchTree<T>::isEmpty() const { return root == nullptr; }

// ----------------------------------------------------------------------------
//  Playlist
// ----------------------------------------------------------------------------
Playlist::Playlist(const std::string& n) : name(n) {}

void Playlist::addSong(const Song& song) { songsList.add(song); songsTree.insert(song); }
bool Playlist::removeSong(const Song& song) { return songsList.remove(song); }
std::vector<Song> Playlist::searchSongs(const std::string& q) const { return songsTree.searchByPartialTitle(q); }
std::vector<Song> Playlist::getAllSongs() const { return songsTree.getAllSongs(); }
bool Playlist::isEmpty() const { return songsList.size == 0; }

// ----------------------------------------------------------------------------
//  User
// ----------------------------------------------------------------------------
User::User(const std::string& user, const std::string& passHash)
    : username(user), hashedPassword(passHash) {}

// ----------------------------------------------------------------------------
//  MusicPlayerLogic
// ----------------------------------------------------------------------------
MusicPlayerLogic::MusicPlayerLogic()
    : currentAppState(AppState::Login),
      allSongs("All Songs"),
      viewMode(ViewMode::AllSongs),
      viewedName("All Songs"),
      playbackIndex(-1),
      hasNow(false),
      isPlaying(false),
      currentVolume(70.f) {
    loadUsers();
    scanMusicDirectory();
    musicPlayer.setVolume(currentVolume);
}

MusicPlayerLogic::~MusicPlayerLogic() {
    if (!currentUser.empty()) saveUserPlaylists(currentUser);
    saveUsers();
}

// ----- auth -----------------------------------------------------------------
void MusicPlayerLogic::attemptLogin(const std::string& user, const std::string& pass) {
    const User* found = usersTree.search(User(user));
    if (found && found->hashedPassword == simpleHash(pass)) {
        currentUser = user;
        loadUserPlaylists(currentUser);
        selectView("All Songs");
        showMessage("Welcome back, " + user + "!");
        setAppState(AppState::MainApp);
    } else {
        showMessage("Invalid username or password.");
    }
}

void MusicPlayerLogic::attemptSignup(const std::string& user, const std::string& pass, const std::string& confirm) {
    if (user.empty() || pass.empty() || confirm.empty()) { showMessage("All fields are required."); return; }
    if (usersTree.search(User(user))) { showMessage("Username already taken."); return; }
    if (user.length() < 3) { showMessage("Username must be at least 3 characters."); return; }
    if (pass.length() < 6) { showMessage("Password must be at least 6 characters."); return; }
    if (pass != confirm)   { showMessage("Passwords do not match."); return; }

    usersTree.insert(User(user, simpleHash(pass)));
    saveUsers();
    showMessage("Account created! You can now log in.");
    setAppState(AppState::Login);
}

void MusicPlayerLogic::logout() {
    if (!currentUser.empty()) saveUserPlaylists(currentUser);
    currentUser.clear();
    musicPlayer.stop();
    isPlaying = false; hasNow = false;
    playbackContext.clear(); playbackIndex = -1;
    upcomingQueue.clear(); history.clear();
    selectView("All Songs");
    showMessage("Signed out.");
    setAppState(AppState::Login);
}

// ----- playlists / views -----------------------------------------------------
const std::vector<Playlist>& MusicPlayerLogic::getUserPlaylists() const {
    static const std::vector<Playlist> empty;
    const User* u = usersTree.search(User(currentUser));
    return u ? u->playlists : empty;
}

void MusicPlayerLogic::createPlaylist(const std::string& name) {
    if (currentUser.empty()) { showMessage("Log in to create playlists."); return; }
    if (name.empty()) { showMessage("Playlist name cannot be empty."); return; }
    User* u = getMutableUser(currentUser);
    if (!u) { showMessage("Error: user not found."); return; }
    for (const auto& p : u->playlists)
        if (p.name == name) { showMessage("A playlist with that name already exists."); return; }
    u->playlists.emplace_back(name);
    saveUserPlaylists(currentUser);
    showMessage("Created playlist \"" + name + "\".");
}

// IMPORTANT: changing the viewed list must NOT stop playback (old code did).
void MusicPlayerLogic::selectView(const std::string& name) {
    if (name == "All Songs")    { viewMode = ViewMode::AllSongs; viewedName = "All Songs"; }
    else if (name == "Queue")   { viewMode = ViewMode::Queue;    viewedName = "Queue"; }
    else                        { viewMode = ViewMode::Custom;   viewedName = name; }
}

std::vector<Song> MusicPlayerLogic::getDisplaySongs(const std::string& query) const {
    std::vector<Song> out;
    if (viewMode == ViewMode::Queue) {
        std::string q = toLower(query);
        for (const auto& s : upcomingQueue)
            if (query.empty() || toLower(s.title).find(q) != std::string::npos) out.push_back(s);
    }
    else if (viewMode == ViewMode::AllSongs) {
        out = query.empty() ? allSongs.getAllSongs() : allSongs.searchSongs(query);
    }
    else { // Custom
        const User* u = usersTree.search(User(currentUser));
        if (u) for (const auto& p : u->playlists)
            if (p.name == viewedName) {
                out = query.empty() ? p.getAllSongs() : p.searchSongs(query);
                break;
            }
    }
    return out;
}

// ----- playback core ---------------------------------------------------------
void MusicPlayerLogic::playSong(const Song& song, bool recordHistory) {
    if (musicPlayer.openFromFile(song.filePath)) {
        musicPlayer.setVolume(currentVolume);
        musicPlayer.play();
        isPlaying = true;
        nowPlaying = song; hasNow = true;
        if (recordHistory) history.push(song);
        showMessage("Now playing: " + song.title);
    } else {
        isPlaying = false;
        showMessage("Couldn't open file: " + song.title);
    }
}

void MusicPlayerLogic::playFromDisplay(int displayIndex, const std::string& query) {
    std::vector<Song> songs = getDisplaySongs(query);
    if (displayIndex < 0 || displayIndex >= static_cast<int>(songs.size())) return;
    Song chosen = songs[displayIndex];

    if (viewMode == ViewMode::Queue) {
        // Clicking a queued item plays it and consumes everything before it,
        // matching how queues behave in real players.
        for (auto it = upcomingQueue.begin(); it != upcomingQueue.end(); ++it)
            if (it->filePath == chosen.filePath) { upcomingQueue.erase(upcomingQueue.begin(), it + 1); break; }
        playbackContext.clear(); playbackIndex = -1; // subsequent "next" pulls from queue/stops
        playSong(chosen, true);
    } else {
        // Snapshot the visible list as the playback context so Next/Prev walk
        // exactly what the user sees.
        playbackContext = songs;
        playbackIndex = displayIndex;
        playSong(chosen, true);
    }
}

void MusicPlayerLogic::togglePlayPause() {
    auto st = musicPlayer.getStatus();
    if (st == sf::Music::Playing)      { musicPlayer.pause(); isPlaying = false; }
    else if (st == sf::Music::Paused)  { musicPlayer.play();  isPlaying = true;  }
    else if (!playbackContext.empty()) { playSong(playbackContext[playbackIndex < 0 ? 0 : playbackIndex], true); }
    else if (hasNow)                   { playSong(nowPlaying, true); }
    else                               { showMessage("Select a song to play."); }
}

void MusicPlayerLogic::playNext() {
    if (!upcomingQueue.empty()) {                 // queue takes priority
        Song s = upcomingQueue.front(); upcomingQueue.pop_front();
        playSong(s, true); return;
    }
    if (!playbackContext.empty()) {               // otherwise advance the context
        playbackIndex = (playbackIndex + 1) % static_cast<int>(playbackContext.size());
        playSong(playbackContext[playbackIndex], true); return;
    }
    musicPlayer.stop(); isPlaying = false;
    showMessage("Nothing left to play.");
}

// FIXED: the original double-popped the history stack, corrupting it. Here we
// pop the current track, peek the previous, and replay it WITHOUT re-recording.
void MusicPlayerLogic::playPrev() {
    if (history.size() > 1) {
        history.pop();                 // drop current
        Song prev = history.top();     // previous remains on top
        // keep the context index coherent if the song lives in it
        for (size_t i = 0; i < playbackContext.size(); ++i)
            if (playbackContext[i].filePath == prev.filePath) { playbackIndex = static_cast<int>(i); break; }
        playSong(prev, false);
    } else if (hasNow) {
        musicPlayer.setPlayingOffset(sf::Time::Zero);
        musicPlayer.play(); isPlaying = true;
        showMessage("Restarted track.");
    }
}

void MusicPlayerLogic::seek(float secondsDelta) {
    if (musicPlayer.getStatus() == sf::Music::Stopped) return;
    sf::Time t = musicPlayer.getPlayingOffset() + sf::seconds(secondsDelta);
    if (t < sf::Time::Zero) t = sf::Time::Zero;
    if (t > musicPlayer.getDuration()) t = musicPlayer.getDuration();
    musicPlayer.setPlayingOffset(t);
}

void MusicPlayerLogic::setOffsetNormalized(float n) {
    if (musicPlayer.getStatus() == sf::Music::Stopped) return;
    n = std::max(0.f, std::min(1.f, n));
    musicPlayer.setPlayingOffset(sf::seconds(musicPlayer.getDuration().asSeconds() * n));
}

void MusicPlayerLogic::adjustVolume(int delta) {
    setVolumeNormalized((currentVolume + delta) / 100.f);
}
void MusicPlayerLogic::setVolumeNormalized(float n) {
    currentVolume = std::max(0.f, std::min(100.f, n * 100.f));
    musicPlayer.setVolume(currentVolume);
}

// ----- queue / add -----------------------------------------------------------
void MusicPlayerLogic::addToQueue(const Song& s) {
    upcomingQueue.push_back(s);
    showMessage("Added \"" + s.title + "\" to queue.");
}

void MusicPlayerLogic::addToPlaylist(const Song& s, const std::string& playlistName) {
    if (currentUser.empty()) { showMessage("Log in to edit playlists."); return; }
    User* u = getMutableUser(currentUser);
    if (!u) { showMessage("Error: user not found."); return; }
    for (auto& p : u->playlists) {
        if (p.name == playlistName) {
            for (int i = 0; i < p.songsList.size; ++i)
                if (*p.songsList.get(i) == s) { showMessage("Already in \"" + playlistName + "\"."); return; }
            p.addSong(s);
            saveUserPlaylists(currentUser);
            showMessage("Added \"" + s.title + "\" to \"" + playlistName + "\".");
            return;
        }
    }
    showMessage("Playlist \"" + playlistName + "\" not found.");
}

// ----- toast + tick ----------------------------------------------------------
void MusicPlayerLogic::showMessage(const std::string& msg) { currentMessage = msg; messageTimer.restart(); }

void MusicPlayerLogic::update() {
    // FIXED end-of-track detection. The old condition also required
    // offset >= duration, but SFML resets the offset to 0 when a track stops,
    // so that branch never fired and auto-advance silently never worked.
    if (isPlaying && musicPlayer.getStatus() == sf::Music::Stopped)
        playNext();
}

// ----- music directory scan --------------------------------------------------
void MusicPlayerLogic::scanMusicDirectory() {
    namespace fs = std::filesystem;
    // Try a few sensible locations instead of one hard-coded absolute path.
    // A relative "assets" folder next to the executable is the portable choice;
    // the absolute fallbacks match the paths seen in the original project.
    const std::vector<std::string> candidates = {
        "assets",
        "ConsoleApplication6/assets",
        "C:/Users/pc/source/repos/ConsoleApplication6/assets",
        "C:/Users/CT/source/repos/ConsoleApplication6/ConsoleApplication6/assets"
    };

    std::string dir;
    for (const auto& c : candidates)
        if (fs::exists(c) && fs::is_directory(c)) { dir = c; break; }

    if (dir.empty()) {
        showMessage("No 'assets' music folder found - add one next to the .exe.");
        return;
    }

    int added = 0;
    for (const auto& entry : fs::directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        std::string path = entry.path().string();
        std::string ext  = toLower(entry.path().extension().string());
        if (ext != ".ogg" && ext != ".wav" && ext != ".flac" && ext != ".mp3") continue;

        if (allSongs.songsTree.search(Song(path)) != nullptr) continue; // de-dupe

        std::string title = entry.path().stem().string(); // filename without extension
        sf::Time dur = sf::Time::Zero;
        sf::Music probe; // open briefly just to read the duration for the UI
        if (probe.openFromFile(path)) dur = probe.getDuration();

        allSongs.addSong(Song(path, title, "Unknown Artist", dur));
        ++added;
    }
    showMessage("Loaded " + std::to_string(added) + " songs from your library.");
}

// ----- file I/O --------------------------------------------------------------
void MusicPlayerLogic::loadUsers() {
    std::ifstream in("users.txt");
    if (!in.is_open()) return;
    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        std::string user, hash;
        if (std::getline(ss, user, ':') && std::getline(ss, hash))
            if (!usersTree.search(User(user))) usersTree.insert(User(user, hash));
    }
}

void MusicPlayerLogic::saveUsers() {
    std::ofstream out("users.txt");
    if (!out.is_open()) return;
    for (const auto& u : usersTree.getAllItems())
        out << u.username << ":" << u.hashedPassword << "\n";
}

void MusicPlayerLogic::loadUserPlaylists(const std::string& username) {
    User* u = getMutableUser(username);
    if (!u) return;
    std::ifstream in(username + "_playlists.txt");
    if (!in.is_open()) return;

    std::string line; Playlist* cur = nullptr;
    while (std::getline(in, line)) {
        if (line.rfind("PLAYLIST:", 0) == 0) {
            std::string name = line.substr(9);
            cur = nullptr;
            for (auto& p : u->playlists) if (p.name == name) { cur = &p; break; }
            if (!cur) { u->playlists.emplace_back(name); cur = &u->playlists.back(); }
        }
        else if (line.rfind("SONG:", 0) == 0 && cur) {
            std::stringstream ss(line.substr(5));
            std::string path, title, artist;
            ss >> std::quoted(path) >> std::quoted(title) >> std::quoted(artist);
            if (!path.empty()) cur->addSong(Song(path, title, artist));
        }
    }
}

void MusicPlayerLogic::saveUserPlaylists(const std::string& username) {
    std::ofstream out(username + "_playlists.txt");
    if (!out.is_open()) return;
    const User* u = usersTree.search(User(username));
    if (!u) return;
    for (const auto& p : u->playlists) {
        out << "PLAYLIST:" << p.name << "\n";
        for (const auto& s : p.getAllSongs())
            out << "SONG:" << std::quoted(s.filePath) << " "
                << std::quoted(s.title) << " " << std::quoted(s.artist) << "\n";
    }
}

User* MusicPlayerLogic::getMutableUser(const std::string& username) {
    return usersTree.search(User(username));
}

// ----------------------------------------------------------------------------
//  Explicit template instantiations (definitions live in this .cpp)
// ----------------------------------------------------------------------------
template class DoublyLinkedList<Song>;
template class BinarySearchTree<Song>;
template class BinarySearchTree<User>;
