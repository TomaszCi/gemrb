// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <vorbis/vorbisfile.h>

// A decoder with its own copy of the file. vorbisfile reads it through these functions.
struct ogg {
	OggVorbis_File file;
	size_t size;
	size_t pos;
	uint8_t data[];
};

static size_t ogg_read(void* out, size_t size, size_t count, void* source)
{
	struct ogg* ogg = source;
	size_t bytes = size * count;
	if (bytes > ogg->size - ogg->pos) bytes = ogg->size - ogg->pos;
	memcpy(out, ogg->data + ogg->pos, bytes);
	ogg->pos += bytes;
	return size ? bytes / size : 0;
}

static int ogg_seek(void* source, ogg_int64_t offset, int whence)
{
	struct ogg* ogg = source;
	const ogg_int64_t base = whence == SEEK_SET ? 0 : (ogg_int64_t) (whence == SEEK_CUR ? ogg->pos : ogg->size);
	if (offset < -base || offset > (ogg_int64_t) ogg->size - base) return -1;
	ogg->pos = (size_t) (base + offset);
	return 0;
}

static long ogg_tell(void* source)
{
	return (long) ((struct ogg*) source)->pos;
}

// Gives 0 if it is no Ogg Vorbis file. info gets the channels, the rate and the number of samples of each channel.
uint64_t gemrb_audio_ogg_open(const uint8_t* data, size_t size, int64_t* info, size_t infoSize)
{
	struct ogg* ogg = infoSize == 3 ? calloc(1, sizeof(struct ogg) + size) : NULL;
	if (!ogg) return 0;
	if (size) memcpy(ogg->data, data, size);
	ogg->size = size;
	const ov_callbacks callbacks = { ogg_read, ogg_seek, NULL, ogg_tell };
	if (ov_open_callbacks(ogg, &ogg->file, NULL, 0, callbacks) < 0) {
		free(ogg);
		return 0;
	}
	const vorbis_info* format = ov_info(&ogg->file, -1);
	info[0] = format->channels;
	info[1] = format->rate;
	info[2] = ov_pcm_total(&ogg->file, -1);
	return (uint64_t) (uintptr_t) ogg;
}

// The number of samples of all channels that were written, 0 at the end.
size_t gemrb_audio_ogg_read(uint64_t handle, int16_t* out, size_t count)
{
	struct ogg* ogg = (struct ogg*) (uintptr_t) handle;
	const uint16_t one = 1;
	const int bigEndian = *(const uint8_t*) &one == 0;
	size_t done = 0;
	while (done < count) {
		const size_t left = count - done;
		int section;
		const long bytes = ov_read(&ogg->file, (char*) (out + done), left > 4096 ? 8192 : (int) left * 2, bigEndian, 2, 1, &section);
		if (bytes == OV_HOLE) continue;
		if (bytes <= 0) break;
		done += (size_t) bytes / 2;
	}
	return done;
}

void gemrb_audio_ogg_close(uint64_t handle)
{
	struct ogg* ogg = (struct ogg*) (uintptr_t) handle;
	ov_clear(&ogg->file);
	free(ogg);
}
