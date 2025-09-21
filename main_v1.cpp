#include <iostream>
#include <vector>
#include <set>
#include <algorithm>
#include <thread>
#include <chrono>
#include <map>

#include "MidiFile.h"
#include "Options.h"
using namespace std;
using namespace smf;

const int NUM_COLUMNS = 4;
const int SCREEN_HEIGHT = 20;
const float FRAME_DURATION = 0.05f;  // saniye (20 FPS gibi)

struct Tile {
    double startTime; // MIDI'deki zaman (saniye)
    int column;
    double yPos; // ekrandaki konum (float, 0 en üst)
};

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void drawScreen(const vector<Tile>& tiles, double currentTime) {
    vector<string> screen(SCREEN_HEIGHT, string(NUM_COLUMNS, ' '));

    for (const auto& tile : tiles) {
        double elapsed = currentTime - tile.startTime;
        int y = int(elapsed / FRAME_DURATION);

        int screenY = y;
        if (screenY >= 0 && screenY < SCREEN_HEIGHT) {
            screen[screenY][tile.column] = '#';
        }
    }

    clearScreen();
    for (const auto& row : screen) {
        cout << "|" << row << "|" << endl;
    }
}

int main() {
    string filePath;
    cout << "MIDI dosya yolunu gir: ";
    getline(cin, filePath);

    MidiFile midi;
    if (!midi.read(filePath)) {
        cerr << "Dosya okunamadı." << endl;
        return 1;
    }

    midi.doTimeAnalysis();
    midi.linkNotePairs();
    midi.joinTracks();

    // Notaları sütunlara eşle
    set<int> noteSet;
    for (int i = 0; i < midi[0].size(); ++i) {
        MidiEvent& ev = midi[0][i];
        if (ev.isNoteOn()) {
            noteSet.insert(ev.getKeyNumber());
        }
    }

    vector<int> sortedNotes(noteSet.begin(), noteSet.end());
    map<int, int> noteToColumn;
    for (size_t i = 0; i < sortedNotes.size(); ++i) {
        noteToColumn[sortedNotes[i]] = i % NUM_COLUMNS;
    }

    // Tile listesi oluştur
    vector<Tile> tiles;
    for (int i = 0; i < midi[0].size(); ++i) {
        MidiEvent& ev = midi[0][i];
        if (ev.isNoteOn()) {
            Tile t;
            t.startTime = ev.seconds;
            t.column = noteToColumn[ev.getKeyNumber()];
            t.yPos = 0.0;
            tiles.push_back(t);
        }
    }

    // Zaman sıralaması
    sort(tiles.begin(), tiles.end(), [](const Tile& a, const Tile& b) {
        return a.startTime < b.startTime;
    });

    // Ana animasyon döngüsü
    double currentTime = 0.0;
    double endTime = tiles.back().startTime + SCREEN_HEIGHT * FRAME_DURATION;

    while (currentTime <= endTime) {
        drawScreen(tiles, currentTime);
        std::this_thread::sleep_for(std::chrono::milliseconds(int(FRAME_DURATION * 1000)));
        currentTime += FRAME_DURATION;
    }

    cout << "Bitti!" << endl;
    return 0;
}
