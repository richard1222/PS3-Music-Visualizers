#ifndef NL_COVERART_H
#define NL_COVERART_H
#include <stddef.h>
/* Folder cover art for local music (v1.21).
 *
 * A playing track's folder is checked for a small set of artwork
 * file names (folder.jpg first - the convention media players
 * agree on). The image is decoded once with stb_image, converted
 * to a BMP cache file in USRDIR/artcache (named by a hash of the
 * folder path, so every track in a folder shares one decode), and
 * later plays load the BMP directly - the renderer only speaks
 * BMP, and the cache keeps JPEG/PNG decode off the play path.
 *
 * Caps, mirroring BrewStore's screenshot rules: the source file
 * must be at most COVERART_MAX_BYTES, its header must report at
 * most COVERART_MAX_W x COVERART_MAX_H and COVERART_MAX_PIXELS
 * pixels (checked with stbi_info before any big allocation), and
 * the BMP cache is pruned back to COVERART_CACHE_CAP bytes,
 * oldest first, whenever a new entry lands.
 *
 * The find/name/prune half is plain C (host-tested); the decode
 * half is PS3-only and returns an SDL surface. */
#define COVERART_MAX_BYTES (4L*1024*1024)
#define COVERART_MAX_W 2048
#define COVERART_MAX_H 1152
#define COVERART_MAX_PIXELS (8L*1024*1024)
#define COVERART_CACHE_CAP (48L*1024*1024)

/* First existing artwork file in `folder`, as a full path in out.
 * Returns 0 on success, -1 when the folder holds no artwork (or
 * only artwork over the size cap). */
int coverart_find(const char *folder,char *out,size_t out_size);
/* "artcache/<hash>.bmp" - stable per-folder cache file name. */
void coverart_cache_name(const char *folder,char *out,size_t out_size);
/* Delete oldest .bmp files in `dir` until the total size is at
 * most cap bytes. Returns the number of files deleted. */
int coverart_cache_prune(const char *dir,long cap);

#ifdef NEON_PS3
#include <SDL.h>
/* Load the artwork for `folder`: the cached BMP when one exists,
 * otherwise find + decode + cache. cache_bmp_path is the full
 * path the cache entry lives at (ASSETS + coverart_cache_name).
 * Returns an owned surface, or NULL when there is no usable art.
 * On a fresh decode the cache directory is pruned to the cap. */
SDL_Surface *coverart_load(const char *folder,const char *cache_bmp_path,const char *cache_dir);
#endif
#endif
