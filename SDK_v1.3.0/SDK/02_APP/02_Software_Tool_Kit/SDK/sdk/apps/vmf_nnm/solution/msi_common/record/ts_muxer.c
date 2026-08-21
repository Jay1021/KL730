/**
 * ts_muxer.c
 *
 * Lightweight MPEG-2 TS muxer — file recording use case.
 *
 * TS packet = 188 bytes
 *   [sync 0x47][TEI|PUSI|TP|PID(13b)][AFC(2b)|CC(4b)][payload 184B]
 *
 * Write order per IDR:
 *   PAT → PMT → PES packets (video/audio interleaved by caller)
 */

#include "include/ts_muxer.h"

#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* -------------------------------------------------------------------------- */
/*  Internal helpers                                                           */
/* -------------------------------------------------------------------------- */

/** Write a single 188-byte TS null-padded packet to file. */
static int _write_packet(FILE *fp, const uint8_t *pkt)
{
    if (fwrite(pkt, 1, TSC_TS_PACKET_SIZE, fp) != TSC_TS_PACKET_SIZE)
        return -1;
    return 0;
}

/**
 * Build and write a single TS packet.
 *
 * @param fp          output file
 * @param pid         13-bit PID
 * @param pusi        Payload Unit Start Indicator (1 = first packet of PES)
 * @param cc          continuity counter (caller increments after)
 * @param af_stuffing number of stuffing bytes needed (0 = no adaptation field)
 * @param data        payload bytes to embed
 * @param data_len    number of bytes from @data to embed (≤ 184)
 */
static int _write_ts_packet(FILE *fp, uint16_t pid, int pusi,
                             uint8_t cc, int af_stuffing,
                             const uint8_t *data, int data_len)
{
    uint8_t pkt[TSC_TS_PACKET_SIZE];
    memset(pkt, 0xFF, sizeof(pkt));  /* default fill = stuffing */

    int pos = 0;

    /* header */
    pkt[pos++] = 0x47;                              /* sync */
    pkt[pos++] = (uint8_t)(((pusi ? 1 : 0) << 6) | ((pid >> 8) & 0x1F));
    pkt[pos++] = (uint8_t)(pid & 0xFF);

    if (af_stuffing > 0) {
        /* adaptation field present + payload present */
        pkt[pos++] = (uint8_t)(0x30 | (cc & 0x0F));
        /* adaptation_field_length: stuffing_bytes - 1 (the length byte itself) */
        int af_len = af_stuffing - 1;
        pkt[pos++] = (uint8_t)af_len;              /* AF length */
        if (af_len > 0) {
            pkt[pos++] = 0x00;                     /* AF flags (no PCR etc.) */
            /* remaining af_len-1 bytes are already 0xFF from memset */
            pos += (af_len - 1);
        }
    } else {
        /* payload only */
        pkt[pos++] = (uint8_t)(0x10 | (cc & 0x0F));
    }

    /* copy payload */
    if (data && data_len > 0)
        memcpy(pkt + pos, data, (size_t)data_len);

    return _write_packet(fp, pkt);
}

/* -------------------------------------------------------------------------- */
/*  CRC-32 (ISO 13818-1 / MPEG-2)                                             */
/* -------------------------------------------------------------------------- */

static uint32_t _crc32_table[256];
static int      _crc32_ready = 0;

static void _crc32_init(void)
{
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i << 24;
        for (int j = 0; j < 8; j++)
            c = (c & 0x80000000U) ? ((c << 1) ^ 0x04C11DB7U) : (c << 1);
        _crc32_table[i] = c;
    }
    _crc32_ready = 1;
}

static uint32_t _crc32(const uint8_t *buf, int len)
{
    if (!_crc32_ready) _crc32_init();
    uint32_t crc = 0xFFFFFFFFU;
    for (int i = 0; i < len; i++)
        crc = (crc << 8) ^ _crc32_table[((crc >> 24) ^ buf[i]) & 0xFF];
    return crc;
}

/* -------------------------------------------------------------------------- */
/*  PAT                                                                        */
/* -------------------------------------------------------------------------- */

static int _write_pat(TSCHandle h)
{
    /* 12 bytes section data + 4 bytes CRC32 = 16 bytes */
    uint8_t section[16];
    int     s = 0;

    section[s++] = 0x00;                  /* table_id = PAT */
    section[s++] = 0xB0;                  /* section_syntax=1, 0, reserved(2), length(hi) */
    section[s++] = 0x0D;                  /* section_length = 13 (9 bytes + 4 CRC) */
    section[s++] = 0x00; section[s++] = 0x01; /* transport_stream_id */
    section[s++] = 0xC1;                  /* reserved(2) version(5) current(1) */
    section[s++] = 0x00;                  /* section_number */
    section[s++] = 0x00;                  /* last_section_number */
    /* program_num + PMT PID */
    section[s++] = 0x00; section[s++] = TSC_PROGRAM_NUM; /* program_number */
    section[s++] = (uint8_t)(0xE0 | ((TSC_PID_PMT >> 8) & 0x1F));
    section[s++] = (uint8_t)(TSC_PID_PMT & 0xFF);

    uint32_t crc = _crc32(section, s);
    section[s++] = (uint8_t)(crc >> 24);
    section[s++] = (uint8_t)(crc >> 16);
    section[s++] = (uint8_t)(crc >>  8);
    section[s++] = (uint8_t)(crc);

    /* embed in TS packet with pointer_field=0x00 */
    uint8_t payload[TSC_TS_PAYLOAD_SIZE];
    memset(payload, 0xFF, sizeof(payload));
    payload[0] = 0x00;          /* pointer_field */
    memcpy(payload + 1, section, (size_t)s);

    int ret = _write_ts_packet(h->fp, TSC_PID_PAT, 1, h->cc_pat, 0,
                                payload, TSC_TS_PAYLOAD_SIZE);
    h->cc_pat = (h->cc_pat + 1) & 0x0F;
    return ret;
}

/* -------------------------------------------------------------------------- */
/*  PMT                                                                        */
/* -------------------------------------------------------------------------- */

static int _write_pmt(TSCHandle h)
{
    uint8_t section[64];
    int     s = 0;

    /* fixed header */
    section[s++] = 0x02;                   /* table_id = PMT */
    /* section_syntax=1, reserved=1, section_length: fill later */
    section[s++] = 0xB0;
    int len_pos = s;
    section[s++] = 0x00;                   /* length placeholder */
    section[s++] = 0x00; section[s++] = TSC_PROGRAM_NUM;
    section[s++] = 0xC1;                   /* version/current */
    section[s++] = 0x00;                   /* section_number */
    section[s++] = 0x00;                   /* last_section_number */
    /* PCR_PID: use video PID if has video, else audio */
    uint16_t pcr_pid = h->has_video ? TSC_PID_VIDEO : TSC_PID_AUDIO;
    section[s++] = (uint8_t)(0xE0 | ((pcr_pid >> 8) & 0x1F));
    section[s++] = (uint8_t)(pcr_pid & 0xFF);
    section[s++] = 0xF0; section[s++] = 0x00;  /* program_info_length = 0 */

    /* video stream */
    if (h->has_video) {
        section[s++] = h->video_stream_type;
        section[s++] = (uint8_t)(0xE0 | ((TSC_PID_VIDEO >> 8) & 0x1F));
        section[s++] = (uint8_t)(TSC_PID_VIDEO & 0xFF);
        section[s++] = 0xF0; section[s++] = 0x00;  /* ES_info_length = 0 */
    }

    /* audio stream */
    if (h->has_audio) {
        section[s++] = h->audio_stream_type;
        section[s++] = (uint8_t)(0xE0 | ((TSC_PID_AUDIO >> 8) & 0x1F));
        section[s++] = (uint8_t)(TSC_PID_AUDIO & 0xFF);
        section[s++] = 0xF0; section[s++] = 0x00;
    }

    /* fill section_length = bytes after length field up to end of CRC */
    int section_len = (s - len_pos - 1) + 4; /* +4 for CRC */
    section[len_pos] = (uint8_t)section_len;

    uint32_t crc = _crc32(section, s);
    section[s++] = (uint8_t)(crc >> 24);
    section[s++] = (uint8_t)(crc >> 16);
    section[s++] = (uint8_t)(crc >>  8);
    section[s++] = (uint8_t)(crc);

    uint8_t payload[TSC_TS_PAYLOAD_SIZE];
    memset(payload, 0xFF, sizeof(payload));
    payload[0] = 0x00;  /* pointer_field */
    memcpy(payload + 1, section, (size_t)s);

    int ret = _write_ts_packet(h->fp, TSC_PID_PMT, 1, h->cc_pmt, 0,
                                payload, TSC_TS_PAYLOAD_SIZE);
    h->cc_pmt = (h->cc_pmt + 1) & 0x0F;
    return ret;
}

/* -------------------------------------------------------------------------- */
/*  PES + TS packetization                                                     */
/* -------------------------------------------------------------------------- */

/**
 * Encode a 33-bit PTS value into the 5-byte PES PTS field.
 * Format: marker(4b) | pts[32..30](3b) | marker | pts[29..15](15b) | marker | pts[14..0](15b) | marker
 */
static void _encode_pts(uint8_t *buf, uint8_t prefix, uint64_t pts)
{
    buf[0] = (uint8_t)((prefix << 4) | (((pts >> 30) & 0x07) << 1) | 0x01);
    buf[1] = (uint8_t)((pts >> 22) & 0xFF);
    buf[2] = (uint8_t)((((pts >> 15) & 0x7F) << 1) | 0x01);
    buf[3] = (uint8_t)((pts >>  7) & 0xFF);
    buf[4] = (uint8_t)(((pts & 0x7F) << 1) | 0x01);
}

static int _write_pes_v2(TSCHandle h,
                         uint16_t pid, uint8_t sid, uint8_t *cc,
                         const uint8_t *payload, uint32_t payload_size,
                         uint32_t sec, uint32_t usec)
{
    /* PTS in 90kHz */
    uint64_t pts = (uint64_t)sec * 90000ULL + (uint64_t)usec * 9ULL / 100ULL;

    /* PES header: 14 bytes */
    uint8_t pes_hdr[14];
    pes_hdr[0] = 0x00;
    pes_hdr[1] = 0x00;
    pes_hdr[2] = 0x01;
    pes_hdr[3] = sid;
    uint16_t pes_pkt_len = (uint16_t)(payload_size + 8);
    pes_hdr[4] = (uint8_t)(pes_pkt_len >> 8);
    pes_hdr[5] = (uint8_t)(pes_pkt_len);
    pes_hdr[6] = 0x80;
    pes_hdr[7] = 0x80;   /* PTS only */
    pes_hdr[8] = 0x05;
    _encode_pts(pes_hdr + 9, 0x02, pts);

    /* Concatenate [pes_hdr | payload] virtually and chop into 184-byte chunks */
    uint32_t total     = (uint32_t)sizeof(pes_hdr) + payload_size;
    uint32_t offset    = 0;
    int      is_first  = 1;

    while (offset < total) {
        uint8_t  pkt_payload[TSC_TS_PAYLOAD_SIZE];
        uint32_t chunk = total - offset;
        int      stuffing = 0;

        if (chunk >= TSC_TS_PAYLOAD_SIZE) {
            chunk = TSC_TS_PAYLOAD_SIZE;
        } else {
            /* last chunk: need stuffing */
            stuffing = TSC_TS_PAYLOAD_SIZE - (int)chunk;
        }

        /* Fill pkt_payload from virtual stream */
        uint32_t filled = 0;
        uint32_t voff   = offset;

        while (filled < chunk) {
            if (voff < (uint32_t)sizeof(pes_hdr)) {
                uint32_t n = (uint32_t)sizeof(pes_hdr) - voff;
                if (n > chunk - filled) n = chunk - filled;
                memcpy(pkt_payload + filled, pes_hdr + voff, n);
                filled += n;
                voff   += n;
            } else {
                uint32_t poff = voff - (uint32_t)sizeof(pes_hdr);
                uint32_t n    = payload_size - poff;
                if (n > chunk - filled) n = chunk - filled;
                memcpy(pkt_payload + filled, payload + poff, n);
                filled += n;
                voff   += n;
            }
        }

        int ret = _write_ts_packet(h->fp, pid, is_first, *cc,
                                   stuffing, pkt_payload, (int)chunk);
        if (ret != 0) return -1;

        *cc      = (*cc + 1) & 0x0F;
        offset  += chunk;
        is_first = 0;
    }
    return 0;
}

/* -------------------------------------------------------------------------- */
/*  Public API                                                                 */
/* -------------------------------------------------------------------------- */

TSCHandle TSC_Init(void)
{
    TSC_Context *ctx = (TSC_Context *)calloc(1, sizeof(TSC_Context));
    return ctx;
}

int TSC_CreateFile(TSCHandle h, const char *path,
                   uint32_t video_cc, uint32_t audio_cc)
{
    if (!h || !path) return -1;

    h->fp = fopen(path, "wb");
    if (!h->fp) return -1;

    h->cc_pat   = 0;
    h->cc_pmt   = 0;
    h->cc_video = 0;
    h->cc_audio = 0;

    h->video_fourcc = video_cc;
    h->audio_fourcc = audio_cc;
    h->has_video    = (video_cc != 0) ? 1 : 0;
    h->has_audio    = (audio_cc != 0) ? 1 : 0;

    /* resolve stream types */
    switch (video_cc) {
        case TSC_FOURCC_H264: h->video_stream_type = TSC_STREAM_TYPE_H264;  break;
        case TSC_FOURCC_H265: h->video_stream_type = TSC_STREAM_TYPE_H265;  break;
        case TSC_FOURCC_JPEG: h->video_stream_type = TSC_STREAM_TYPE_MJPEG; break;
        default:              h->video_stream_type = TSC_STREAM_TYPE_H264;  break;
    }
    switch (audio_cc) {
        case TSC_FOURCC_AAC4: h->audio_stream_type = TSC_STREAM_TYPE_AAC;  break;
        default:              h->audio_stream_type = TSC_STREAM_TYPE_G711; break;
    }

    /* write PAT + PMT */
    if (_write_pat(h) != 0 || _write_pmt(h) != 0) {
        fclose(h->fp);
        h->fp = NULL;
        return -1;
    }

    return 0;
}

int TSC_AddSample(TSCHandle h,
                  uint32_t track_id,
                  const uint8_t *payload, uint32_t size,
                  uint32_t sec, uint32_t usec,
                  int is_keyframe)
{
    if (!h || !h->fp || !payload || size == 0) return -1;

    /* Re-emit PAT+PMT before every keyframe for random-access support */
    if (is_keyframe) {
        if (_write_pat(h) != 0) return -1;
        if (_write_pmt(h) != 0) return -1;
    }

    if (track_id == 0) {
        /* video */
        return _write_pes_v2(h, TSC_PID_VIDEO, TSC_PES_SID_VIDEO,
                              &h->cc_video, payload, size, sec, usec);
    } else {
        /* audio */
        return _write_pes_v2(h, TSC_PID_AUDIO, TSC_PES_SID_AUDIO,
                              &h->cc_audio, payload, size, sec, usec);
    }
}

void TSC_FlushCache(TSCHandle h)
{
    if (h && h->fp)
        fflush(h->fp);
}

void TSC_CommitData(TSCHandle h)
{
    TSC_FlushCache(h);
}

int TSC_CloseFile(TSCHandle h)
{
    if (!h || !h->fp) return -1;
    int ret = fclose(h->fp);
    h->fp = NULL;
    return (ret == 0) ? 0 : -1;
}

void TSC_Release(TSCHandle h)
{
    if (h)
        free(h);
}