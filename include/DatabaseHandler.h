/**
 * @file DatabaseHandler.h
 * @brief Declares the DatabaseHandler class for managing the SQLite song fingerprint database
 *
 * @author Bennett Wolek
 */

#pragma once

#include <string>
#include <vector>
#include <sqlite3.h>

#include "Song.h"
#include "FingerPrint.h"

/**
 * @class DatabaseHandler
 * @brief Manages all interactions with the SQLite fingerprint database
 *
 * DatabaseHandler is responsible for opening and closing the database,
 * inserting songs and their fingerprints, and querying the database
 * to find matching songs based on a set of query fingerprints.
 *
 * The database contains two tables:
 * - songs:        stores song metadata (id, title, artist)
 * - fingerprints: stores fingerprint hashes linked to a song ID
 *
 * A voting strategy is used during matching: each fingerprint hash that
 * appears in both the query and the database casts a vote for its song.
 * Songs are returned ranked by vote count.
 */
class DatabaseHandler {
public:

    /**
     * @brief Constructs a DatabaseHandler in a disconnected state
     *
     * The database is not opened until connect() is called.
     */
    DatabaseHandler();

    /**
     * @brief Destructor — disconnects from the database if still connected
     */
    ~DatabaseHandler();

    /**
     * @brief Opens (or creates) the SQLite database at the given path
     *
     * If the database file does not exist it will be created. On success,
     * both the songs and fingerprints tables are initialized if they are
     * not already present.
     *
     * @param path Filesystem path to the SQLite database file
     * @return true if the connection succeeds
     * @return false if the connection or table initialization fails
     */
    bool connect(const std::string& path);

    /**
     * @brief Closes the database connection and releases resources
     */
    void disconnect();

    /**
     * @brief Inserts a new song record into the database
     *
     * @param title Title of the song
     * @param artist Name of the artist
     * @return The assigned song ID on success, or -1 on failure
     */
    int addSong(const std::string& title, const std::string& artist);

    /**
     * @brief Inserts a collection of fingerprints associated with a song
     *
     * Each fingerprint's hash value, anchor time, anchor frequency, and
     * delta time are stored alongside the given song ID.
     *
     * @param fingerprints Vector of Fingerprint objects to store
     * @param songID ID of the song these fingerprints belong to
     */
    void addFingerprints(const std::vector<Fingerprint>& fingerprints, int songID);

    /**
     * @brief Queries the database for songs that match the given fingerprints
     *
     * Each matching hash casts a vote for its associated song. The returned
     * vector is sorted in descending order by vote count so the best match
     * appears first.
     *
     * @param fingerprints Query fingerprints generated from captured audio
     * @return Vector of song IDs sorted by descending match count
     */
    std::vector<int> findMatches(const std::vector<Fingerprint>& fingerprints);

    /**
     * @brief Retrieves the metadata for a song by its ID
     *
     * @param songID Database ID of the song to look up
     * @return A Song object containing the id, title, and artist.
     *         Returns a Song with id = -1 if no record is found.
     */
    Song getSongDetails(int songID);

    /**
     * @brief Returns whether the database is currently connected
     *
     * @return true if connected
     * @return false otherwise
     */
    bool isConnected() const;

private:

    sqlite3* db;         ///< Raw SQLite database handle
    std::string dbPath;  ///< Filesystem path of the open database
    bool connected;      ///< Tracks whether the database is currently open

    /**
     * @brief Creates the songs and fingerprints tables if they do not exist
     *
     * Called internally by connect() after a successful database open.
     *
     * @return true if both tables were created or already exist
     * @return false if any SQL statement fails
     */
    bool initializeTables();
};
