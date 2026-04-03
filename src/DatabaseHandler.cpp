/**
 * @file DatabaseHandler.cpp
 * @brief Implementation of the DatabaseHandler class
 * @version 1.2
 * @author Bennett Wolek
 */

#include "DatabaseHandler.h"

#include <algorithm>
#include <iostream>
#include <unordered_map>
#include <utility>

/**
 * @brief Constructs a DatabaseHandler in a disconnected state
 */
DatabaseHandler::DatabaseHandler()
    : db(nullptr), dbPath(""), connected(false) {
}

/**
 * @brief Destructor — disconnects from the database if still connected
 */
DatabaseHandler::~DatabaseHandler() {
    if (connected) {
        disconnect();
    }
}

/**
 * @brief Opens (or creates) the SQLite database at the given path
 *
 * @param path Filesystem path to the SQLite database file
 * @return true if the connection and table initialization succeed
 * @return false otherwise
 */
bool DatabaseHandler::connect(const std::string& path) {

    if (connected) {
        return true;
    }

    int result = sqlite3_open(path.c_str(), &db);

    if (result != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to open database at "
                  << path << ": " << sqlite3_errmsg(db) << "\n";
        sqlite3_close(db);
        db = nullptr;
        return false;
    }

    dbPath = path;
    connected = true;

    if (!initializeTables()) {
        disconnect();
        return false;
    }

    return true;
}

/**
 * @brief Closes the database connection and releases resources
 */
void DatabaseHandler::disconnect() {

    if (db != nullptr) {
        sqlite3_close(db);
        db = nullptr;
    }

    dbPath = "";
    connected = false;
}

/**
 * @brief Creates the songs and fingerprints tables if they do not already exist
 *
 * songs table:
 *   id     INTEGER PRIMARY KEY AUTOINCREMENT
 *   title  TEXT NOT NULL
 *   artist TEXT NOT NULL
 *
 * fingerprints table:
 *   id               INTEGER PRIMARY KEY AUTOINCREMENT
 *   song_id          INTEGER NOT NULL  (foreign key → songs.id)
 *   hash_value       INTEGER NOT NULL
 *   anchor_time      INTEGER NOT NULL
 *   anchor_frequency INTEGER NOT NULL
 *   delta_time       INTEGER NOT NULL
 *
 * @return true if both tables exist or were successfully created
 * @return false if any SQL statement fails
 */
bool DatabaseHandler::initializeTables() {

    const char* createSongsTable =
        "CREATE TABLE IF NOT EXISTS songs ("
        "    id     INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    title  TEXT NOT NULL,"
        "    artist TEXT NOT NULL"
        ");";

    const char* createFingerprintsTable =
        "CREATE TABLE IF NOT EXISTS fingerprints ("
        "    id               INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    song_id          INTEGER NOT NULL,"
        "    hash_value       INTEGER NOT NULL,"
        "    anchor_time      INTEGER NOT NULL,"
        "    anchor_frequency INTEGER NOT NULL,"
        "    delta_time       INTEGER NOT NULL,"
        "    FOREIGN KEY (song_id) REFERENCES songs(id)"
        ");";

    //Index on hash_value so findMatches queries are fast
    const char* createHashIndex =
        "CREATE INDEX IF NOT EXISTS idx_hash_value "
        "ON fingerprints (hash_value);";

    char* errMsg = nullptr;

    if (sqlite3_exec(db, createSongsTable, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to create songs table: " << errMsg << "\n";
        sqlite3_free(errMsg);
        return false;
    }

    if (sqlite3_exec(db, createFingerprintsTable, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to create fingerprints table: " << errMsg << "\n";
        sqlite3_free(errMsg);
        return false;
    }

    if (sqlite3_exec(db, createHashIndex, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to create hash index: " << errMsg << "\n";
        sqlite3_free(errMsg);
        return false;
    }

    return true;
}

/**
 * @brief Inserts a new song record into the songs table
 *
 * @param title Title of the song
 * @param artist Name of the artist
 * @return Assigned song ID on success, or -1 on failure
 */
int DatabaseHandler::addSong(const std::string& title, const std::string& artist) {

    if (!connected) {
        std::cerr << "DatabaseHandler: cannot add song, database is not connected.\n";
        return -1;
    }

    const char* sql = "INSERT INTO songs (title, artist) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to prepare addSong statement: "
                  << sqlite3_errmsg(db) << "\n";
        return -1;
    }

    sqlite3_bind_text(stmt, 1, title.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, artist.c_str(), -1, SQLITE_TRANSIENT);

    int songID = -1;

    if (sqlite3_step(stmt) == SQLITE_DONE) {
        songID = static_cast<int>(sqlite3_last_insert_rowid(db));
    } else {
        std::cerr << "DatabaseHandler: failed to insert song: "
                  << sqlite3_errmsg(db) << "\n";
    }

    sqlite3_finalize(stmt);
    return songID;
}

/**
 * @brief Inserts a collection of fingerprints linked to a song
 *
 * All inserts are wrapped in a single transaction for performance.
 *
 * @param fingerprints Vector of Fingerprint objects to store
 * @param songID ID of the song these fingerprints belong to
 */
void DatabaseHandler::addFingerprints(const std::vector<Fingerprint>& fingerprints, int songID) {

    if (!connected) {
        std::cerr << "DatabaseHandler: cannot add fingerprints, database is not connected.\n";
        return;
    }

    if (fingerprints.empty()) {
        return;
    }

    //Wrap all inserts in a transaction — dramatically faster for large batches
    sqlite3_exec(db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);

    const char* sql =
        "INSERT INTO fingerprints "
        "(song_id, hash_value, anchor_time, anchor_frequency, delta_time) "
        "VALUES (?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to prepare addFingerprints statement: "
                  << sqlite3_errmsg(db) << "\n";
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        return;
    }

    for (const Fingerprint& fp : fingerprints) {
        sqlite3_bind_int(stmt, 1, songID);
        sqlite3_bind_int64(stmt, 2, static_cast<sqlite3_int64>(fp.hashValue));
        sqlite3_bind_int(stmt, 3, fp.anchorTime);
        sqlite3_bind_int(stmt, 4, fp.anchorFrequency);
        sqlite3_bind_int(stmt, 5, fp.deltaTime);

        if (sqlite3_step(stmt) != SQLITE_DONE) {
            std::cerr << "DatabaseHandler: failed to insert fingerprint: "
                      << sqlite3_errmsg(db) << "\n";
        }

        //Reset the statement so it can be reused for the next fingerprint
        sqlite3_reset(stmt);
    }

    sqlite3_finalize(stmt);
    sqlite3_exec(db, "COMMIT;", nullptr, nullptr, nullptr);
}

/**
 * @brief Queries the database for songs that match the given fingerprints
 *
 * Each hash in the query that also appears in the database casts one vote
 * for the song it belongs to. The results are sorted by descending vote
 * count so the best candidate is first.
 *
 * @param fingerprints Query fingerprints generated from captured audio
 * @return Vector of song IDs sorted by descending match count
 */
std::vector<int> DatabaseHandler::findMatches(const std::vector<Fingerprint>& fingerprints) {

    std::vector<int> rankedSongIDs;

    if (!connected) {
        std::cerr << "DatabaseHandler: cannot find matches, database is not connected.\n";
        return rankedSongIDs;
    }

    if (fingerprints.empty()) {
        return rankedSongIDs;
    }

    // Count votes by (song_id, anchor_time offset) so only temporally consistent
    // matches rank highly. This avoids false positives from a few generic hashes.
    std::unordered_map<int, std::unordered_map<int, int>> offsetVoteCounts;
    std::unordered_map<int, int> bestSongScores;

    const char* sql =
        "SELECT song_id, anchor_time FROM fingerprints WHERE hash_value = ?;";

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to prepare findMatches statement: "
                  << sqlite3_errmsg(db) << "\n";
        return rankedSongIDs;
    }

    for (const Fingerprint& fp : fingerprints) {
        sqlite3_bind_int64(stmt, 1, static_cast<sqlite3_int64>(fp.hashValue));

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const int songID = sqlite3_column_int(stmt, 0);
            const int databaseAnchorTime = sqlite3_column_int(stmt, 1);
            const int anchorTimeOffset = databaseAnchorTime - fp.anchorTime;

            const int score = ++offsetVoteCounts[songID][anchorTimeOffset];
            auto bestScoreIt = bestSongScores.find(songID);
            if (bestScoreIt == bestSongScores.end() || score > bestScoreIt->second) {
                bestSongScores[songID] = score;
            }
        }

        sqlite3_clear_bindings(stmt);
        sqlite3_reset(stmt);
    }

    sqlite3_finalize(stmt);

    const int queryFingerprintCount = static_cast<int>(fingerprints.size());
    const int minimumConsistentMatches =
        std::max(5, std::min(20, queryFingerprintCount / 25));

    rankedSongIDs.reserve(bestSongScores.size());
    for (const auto& entry : bestSongScores) {
        if (entry.second >= minimumConsistentMatches) {
            rankedSongIDs.push_back(entry.first);
        }
    }

    // Sort descending by the strongest consistent offset score.
    std::sort(rankedSongIDs.begin(), rankedSongIDs.end(),
        [&bestSongScores](int a, int b) {
            return bestSongScores[a] > bestSongScores[b];
        });

    return rankedSongIDs;
}

/**
 * @brief Retrieves the metadata for a song by its database ID
 *
 * @param songID Database ID of the song to look up
 * @return Song object with the matching record.
 *         Returns a Song with id = -1 if no record is found.
 */
Song DatabaseHandler::getSongDetails(int songID) {

    if (!connected) {
        std::cerr << "DatabaseHandler: cannot get song details, database is not connected.\n";
        return Song(-1, "", "");
    }

    const char* sql = "SELECT id, title, artist FROM songs WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "DatabaseHandler: failed to prepare getSongDetails statement: "
                  << sqlite3_errmsg(db) << "\n";
        return Song(-1, "", "");
    }

    sqlite3_bind_int(stmt, 1, songID);

    Song result(-1, "", "");

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        int   id     = sqlite3_column_int(stmt, 0);
        const unsigned char* rawTitle  = sqlite3_column_text(stmt, 1);
        const unsigned char* rawArtist = sqlite3_column_text(stmt, 2);

        std::string title  = rawTitle  ? reinterpret_cast<const char*>(rawTitle)  : "";
        std::string artist = rawArtist ? reinterpret_cast<const char*>(rawArtist) : "";

        result = Song(id, title, artist);
    }

    sqlite3_finalize(stmt);
    return result;
}

/**
 * @brief Returns whether the database is currently connected
 *
 * @return true if connected
 * @return false otherwise
 */
bool DatabaseHandler::isConnected() const {
    return connected;
}
