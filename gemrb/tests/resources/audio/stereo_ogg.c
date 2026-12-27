// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// Writes a stereo Ogg Vorbis file of 0.4 s: 440 Hz on the left and 1000 Hz, getting louder, on the right. See make.py.

#include <math.h>
#include <stdio.h>
#include <vorbis/vorbisenc.h>

static void write_page(const ogg_page* page)
{
	fwrite(page->header, 1, page->header_len, stdout);
	fwrite(page->body, 1, page->body_len, stdout);
}

int main(void)
{
	enum { RATE = 22050, FRAMES = 8820 };
	vorbis_info info;
	vorbis_comment comment;
	vorbis_dsp_state dsp;
	vorbis_block block;
	ogg_stream_state stream;
	ogg_packet packets[3];
	ogg_packet packet;
	ogg_page page;

	vorbis_info_init(&info);
	if (vorbis_encode_init_vbr(&info, 2, RATE, 0.1f)) return 1;
	vorbis_comment_init(&comment);
	vorbis_analysis_init(&dsp, &info);
	vorbis_block_init(&dsp, &block);
	ogg_stream_init(&stream, 1);
	vorbis_analysis_headerout(&dsp, &comment, &packets[0], &packets[1], &packets[2]);
	for (int i = 0; i < 3; ++i) ogg_stream_packetin(&stream, &packets[i]);
	while (ogg_stream_flush(&stream, &page)) write_page(&page);

	float** out = vorbis_analysis_buffer(&dsp, FRAMES);
	for (int i = 0; i < FRAMES; ++i) {
		out[0][i] = 0.5f * sinf(6.2831853f * 440 * i / RATE);
		out[1][i] = 0.8f * i / FRAMES * sinf(6.2831853f * 1000 * i / RATE);
	}
	vorbis_analysis_wrote(&dsp, FRAMES);
	vorbis_analysis_wrote(&dsp, 0);
	while (vorbis_analysis_blockout(&dsp, &block) == 1) {
		vorbis_analysis(&block, NULL);
		vorbis_bitrate_addblock(&block);
		while (vorbis_bitrate_flushpacket(&dsp, &packet)) {
			ogg_stream_packetin(&stream, &packet);
			while (ogg_stream_pageout(&stream, &page)) write_page(&page);
		}
	}
	while (ogg_stream_flush(&stream, &page)) write_page(&page);
	return 0;
}
