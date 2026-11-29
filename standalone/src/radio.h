#ifndef NEON_RADIO_H
#define NEON_RADIO_H
#include <stddef.h>
#include <stdint.h>
/* Internet radio (v1.19): a curl thread fills a byte ring with the
 * station's MP3 stream; the shared minimp3 decoder reads from the
 * ring through radio_read, so EQ, spectrum and the sleep timer treat
 * radio like any other source. Status: 0 stopped, 1 connecting,
 * 2 buffering, 3 streaming (enough buffered to start decoding),
 * -1 ended or failed. */
int radio_start(const char *url,const char *ca_path);
void radio_stop(void);
int radio_status(void);
size_t radio_read(uint8_t *dst,size_t want);
size_t radio_buffered(void);
/* Recording (v1.21): the curl receive path tees the raw stream
 * bytes to a file while the station plays - the file is the
 * stream in its original format, no decode/re-encode. Recording
 * stops cleanly inside radio_stop (station change, stop, exit).
 * radio_record_start returns 0 on success, -1 when no stream is
 * running or the file cannot be opened. */
int radio_record_start(const char *path);
void radio_record_stop(void);
int radio_recording(void);
long radio_record_bytes(void);
int radio_record_seconds(void);
/* File extension for a stream URL: a known audio suffix (.mp3,
 * .aac, .m4a, .ogg) when the URL path ends with one, else "mp3"
 * (the only format the decoder accepts, so the only one a
 * recording can contain in practice). Writes the extension
 * without the dot. */
void radio_record_ext(const char *url,char *out,size_t out_size);
#endif
