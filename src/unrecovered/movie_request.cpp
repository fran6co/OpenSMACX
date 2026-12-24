/*
 * NOT RECOVERED SOURCE. INVENTED FILLER.
 *
 * Something the original link loaded early, and then dropped, asked for a movie
 * library object that is lost (see movie_stream_open.cpp). This function makes
 * that request. Its name and body are guesses, nothing calls it, and no byte of
 * it is in the executable. It cannot live with the Caviar filler: those objects
 * are loaded after the movie player's own.
 */
struct HMMIO__;

int __cdecl unrecovered_movie_stream_open(HMMIO__ **stream, char *path, char *buffer, long size, long offset);

int __cdecl unrecovered_movie_request(char *path) {
    return unrecovered_movie_stream_open(0, path, 0, 0, 0);
}
