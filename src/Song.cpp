/**
 * @file Song.cpp
 * @brief Implementation of the Song class
 *
 * @author Bennett Wolek
 */

#include "Song.h"

/**
 * @brief Constructs a Song with the given ID, title, and artist
 *
 * @param id Unique database identifier for the song
 * @param title Title of the song
 * @param artist Name of the artist
 */
Song::Song(int id, const std::string& title, const std::string& artist)
    : id(id), title(title), artist(artist) {
}

/**
 * @brief Returns the unique database ID of the song
 *
 * @return int Song ID
 */
int Song::getID() const {
    return id;
}

/**
 * @brief Returns the title of the song
 *
 * @return std::string Song title
 */
std::string Song::getTitle() const {
    return title;
}

/**
 * @brief Returns the artist of the song
 *
 * @return std::string Artist name
 */
std::string Song::getArtist() const {
    return artist;
}
