#ifndef INTRO_MOVIE_H
#define INTRO_MOVIE_H

/* Plays GTADATA\movie.smk, or GTADATA\uk\movie.smk when London remaps it.
   A missing file, or s_play_intro_movie set false, returns immediately.
   Closing the window requests a host quit. */
void Host_PlayIntroMovie(void);

#endif
