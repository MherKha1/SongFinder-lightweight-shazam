/**
 * @file Song.h
 * @brief Declares the Song class used to represent a song entry from the database
 *
 * @author Bennett Wolek
 */

#pragma once

#include <string>

/**
 * @class Song
 * @brief Represents a song stored in the database
 *
 * Song is a lightweight data container that holds the unique identifier,
 * title, and artist of a song retrieved from or stored into the database.
 * It is returned by DatabaseHandler when a match is found.
 */
class Song {
public:

    /**
     * @brief Constructs a Song with the given ID, title, and artist
     *
     * @param id Unique database identifier for the song
     * @param title Title of the song
     * @param artist Name of the artist
     */
    Song(int id, const std::string& title, const std::string& artist);

    /**
     * @brief Returns the unique database ID of the song
     *
     * @return int Song ID
     */
    int getID() const;

    /**
     * @brief Returns the title of the song
     *
     * @return std::string Song title
     */
    std::string getTitle() const;

    /**
     * @brief Returns the artist of the song
     *
     * @return std::string Artist name
     */
    std::string getArtist() const;

private:

    int id;             ///< Unique identifier assigned by the database
    std::string title;  ///< Title of the song
    std::string artist; ///< Name of the performing artist
};
