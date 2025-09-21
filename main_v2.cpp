#include <iostream>
#include <vector>
#include <set>
#include <map>
#include <algorithm>
#include <thread>
#include <chrono>
#include <fstream>

#include "MidiFile.h"
#include "Options.h"

using namespace std;
using namespace smf;

const int NUM_COLUMNS = 4;
const int SCREEN_HEIGHT = 20;
const float TICK_DURATION = 0.05f;
const float MIN_DURATION = 0.05f;  // çok kısa notaları filtrele

struct Tile {
    int startTick;
    int endTick;
    int column;
};

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void drawScreen(const vector<Tile>& tiles, int currentTick) {
    vector<string> screen(SCREEN_HEIGHT, string(NUM_COLUMNS, ' '));

    for (const auto& tile : tiles) {
        int y = currentTick - tile.startTick;
        bool stillVisible = (currentTick >= tile.startTick) &&
                            (y < SCREEN_HEIGHT);

        if (stillVisible) {
            if (y >= 0 && y < SCREEN_HEIGHT) {
                screen[y][tile.column] = '#';
            }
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

    vector<Tile> tiles;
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

    // Log dosyası oluştur
    ofstream logFile("tile_log.txt");

    for (int i = 0; i < midi[0].size(); ++i) {
        MidiEvent& ev = midi[0][i];
        if (ev.isNoteOn() && ev.getLinkedEvent() != nullptr) {
            double startSec = ev.seconds;
            double endSec = ev.getLinkedEvent()->seconds;
            double durationSec = endSec - startSec;

            if (durationSec >= MIN_DURATION) {
                Tile t;
                t.startTick = static_cast<int>(startSec / TICK_DURATION);
                t.endTick = static_cast<int>(endSec / TICK_DURATION);
                t.column = noteToColumn[ev.getKeyNumber()];
                tiles.push_back(t);

                // Log'a yaz
                logFile << "Note: " << ev.getKeyNumber()
                        << " StartTick: " << t.startTick
                        << " EndTick: " << t.endTick
                        << " Column: " << t.column << endl;
            }
        }
    }

    logFile.close();

    sort(tiles.begin(), tiles.end(), [](const Tile& a, const Tile& b) {
        return a.startTick < b.startTick;
    });

    int maxTick = tiles.empty() ? 0 : tiles.back().endTick + SCREEN_HEIGHT;

    for (int tick = 0; tick < maxTick; ++tick) {
        drawScreen(tiles, tick);
        this_thread::sleep_for(chrono::milliseconds(int(TICK_DURATION * 1000)));
    }

    cout << "Bitti!" << endl;
    return 0;
}
