/* NOT_FROM_ORIGINAL_SOURCE: reconstruction of the declarations only of the
 * Miles Sound System header the engine compiled against. It declares the 76
 * entry points retail CoDUOMP.exe imports by name from mss32.dll (decorated
 * __stdcall names, modules/engine/config/mss32.def) and the import-library
 * startup helper. Handle types are opaque; the engine supplies the layouts it
 * uses. */
#ifndef MSS_H
#define MSS_H

#ifdef __cplusplus
extern "C" {
#endif

#define AILCALL __stdcall
#define AILCALLBACK __stdcall
#define DXDEC __declspec(dllimport)

typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned int U32;
typedef signed int S32;
typedef float F32;

typedef struct _DIG_DRIVER *HDIGDRIVER;
typedef struct _SAMPLE *HSAMPLE;
typedef struct _STREAM *HSTREAM;
typedef struct h3DPOBJECT *H3DPOBJECT;
typedef H3DPOBJECT H3DSAMPLE;
typedef S32 HPROVIDER;
typedef S32 HPROENUM;
typedef S32 M3DRESULT;
typedef struct _AILSOUNDINFO AILSOUNDINFO;

#define HPROENUM_FIRST 0
#define M3D_NOERR 0
#define DIG_MIXER_CHANNELS 1

typedef S32 (AILCALLBACK *AIL_file_open_callback)(const char *fileName, S32 *fileHandle);
typedef void (AILCALLBACK *AIL_file_close_callback)(S32 fileHandle);
typedef S32 (AILCALLBACK *AIL_file_seek_callback)(S32 fileHandle, S32 offset, S32 type);
typedef S32 (AILCALLBACK *AIL_file_read_callback)(S32 fileHandle, void *buffer, S32 bytes);

/* Import-library helper: registers AIL_shutdown with atexit before startup. */
S32 MSS_auto_cleanup(void);

DXDEC S32 AILCALL AIL_startup(void);
#define AIL_startup() (MSS_auto_cleanup(), AIL_startup())
DXDEC void AILCALL AIL_shutdown(void);
DXDEC S32 AILCALL AIL_set_preference(U32 number, S32 value);
DXDEC char *AILCALL AIL_last_error(void);
DXDEC char *AILCALL AIL_set_redist_directory(const char *dir);
DXDEC void AILCALL AIL_set_file_callbacks(AIL_file_open_callback opencb, AIL_file_close_callback closecb, AIL_file_seek_callback seekcb, AIL_file_read_callback readcb);

DXDEC HDIGDRIVER AILCALL AIL_open_digital_driver(U32 frequency, S32 bits, S32 channels, U32 flags);
DXDEC S32 AILCALL AIL_set_DirectSound_HWND(HDIGDRIVER dig, void *wnd);
DXDEC S32 AILCALL AIL_digital_CPU_percent(HDIGDRIVER dig);
DXDEC void AILCALL AIL_set_digital_master_room_type(HDIGDRIVER dig, S32 roomType);
DXDEC S32 AILCALL AIL_minimum_sample_buffer_size(HDIGDRIVER dig, S32 playbackRate, S32 format);

DXDEC S32 AILCALL AIL_WAV_info(const void *data, AILSOUNDINFO *info);
DXDEC S32 AILCALL AIL_size_processed_digital_audio(U32 destRate, U32 destFormat, S32 numSrcs, const AILSOUNDINFO *src);
DXDEC S32 AILCALL AIL_process_digital_audio(void *destBuffer, S32 destBufferSize, U32 destRate, U32 destFormat, S32 numSrcs, AILSOUNDINFO *src);

DXDEC HSAMPLE AILCALL AIL_allocate_sample_handle(HDIGDRIVER dig);
DXDEC void AILCALL AIL_release_sample_handle(HSAMPLE s);
DXDEC void AILCALL AIL_init_sample(HSAMPLE s);
DXDEC void AILCALL AIL_set_sample_type(HSAMPLE s, S32 format, U32 flags);
DXDEC void AILCALL AIL_set_sample_address(HSAMPLE s, const void *start, U32 len);
DXDEC void AILCALL AIL_set_sample_adpcm_block_size(HSAMPLE s, U32 blockSize);
DXDEC void AILCALL AIL_start_sample(HSAMPLE s);
DXDEC void AILCALL AIL_stop_sample(HSAMPLE s);
DXDEC void AILCALL AIL_resume_sample(HSAMPLE s);
DXDEC void AILCALL AIL_end_sample(HSAMPLE s);
DXDEC U32 AILCALL AIL_sample_status(HSAMPLE s);
DXDEC S32 AILCALL AIL_sample_playback_rate(HSAMPLE s);
DXDEC void AILCALL AIL_set_sample_playback_rate(HSAMPLE s, S32 playbackRate);
DXDEC void AILCALL AIL_set_sample_volume_pan(HSAMPLE s, F32 volume, F32 pan);
DXDEC void AILCALL AIL_sample_volume_pan(HSAMPLE s, F32 *volume, F32 *pan);
DXDEC void AILCALL AIL_set_sample_loop_count(HSAMPLE s, S32 loopCount);
DXDEC void AILCALL AIL_set_sample_reverb_levels(HSAMPLE s, F32 dryLevel, F32 wetLevel);
DXDEC void AILCALL AIL_sample_ms_position(HSAMPLE s, S32 *totalMilliseconds, S32 *currentMilliseconds);
DXDEC void AILCALL AIL_set_sample_ms_position(HSAMPLE s, S32 milliseconds);
DXDEC U32 AILCALL AIL_sample_position(HSAMPLE s);
DXDEC S32 AILCALL AIL_sample_buffer_ready(HSAMPLE s);
DXDEC void AILCALL AIL_load_sample_buffer(HSAMPLE s, U32 bufferNum, const void *buffer, U32 len);

DXDEC HSTREAM AILCALL AIL_open_stream(HDIGDRIVER dig, const char *filename, S32 streamMem);
DXDEC void AILCALL AIL_close_stream(HSTREAM stream);
DXDEC void AILCALL AIL_start_stream(HSTREAM stream);
DXDEC void AILCALL AIL_pause_stream(HSTREAM stream, S32 onOff);
DXDEC S32 AILCALL AIL_stream_status(HSTREAM stream);
DXDEC S32 AILCALL AIL_stream_playback_rate(HSTREAM stream);
DXDEC void AILCALL AIL_set_stream_playback_rate(HSTREAM stream, S32 rate);
DXDEC void AILCALL AIL_set_stream_volume_pan(HSTREAM stream, F32 volume, F32 pan);
DXDEC void AILCALL AIL_stream_volume_pan(HSTREAM stream, F32 *volume, F32 *pan);
DXDEC void AILCALL AIL_set_stream_loop_count(HSTREAM stream, S32 count);
DXDEC void AILCALL AIL_set_stream_reverb_levels(HSTREAM stream, F32 dryLevel, F32 wetLevel);
DXDEC void AILCALL AIL_stream_ms_position(HSTREAM stream, S32 *totalMilliseconds, S32 *currentMilliseconds);
DXDEC void AILCALL AIL_set_stream_ms_position(HSTREAM stream, S32 milliseconds);

DXDEC S32 AILCALL AIL_enumerate_3D_providers(HPROENUM *next, HPROVIDER *dest, char **name);
DXDEC M3DRESULT AILCALL AIL_open_3D_provider(HPROVIDER lib);
DXDEC void AILCALL AIL_close_3D_provider(HPROVIDER lib);
DXDEC void AILCALL AIL_3D_provider_attribute(HPROVIDER lib, const char *name, void *val);
DXDEC S32 AILCALL AIL_set_3D_provider_preference(HPROVIDER lib, const char *name, const void *val);
DXDEC void AILCALL AIL_set_3D_distance_factor(HPROVIDER lib, F32 factor);
DXDEC void AILCALL AIL_set_3D_room_type(HPROVIDER lib, S32 roomType);

DXDEC H3DSAMPLE AILCALL AIL_allocate_3D_sample_handle(HPROVIDER lib);
DXDEC S32 AILCALL AIL_set_3D_sample_info(H3DSAMPLE s, const AILSOUNDINFO *info);
DXDEC void AILCALL AIL_set_3D_position(H3DPOBJECT obj, F32 x, F32 y, F32 z);
DXDEC void AILCALL AIL_3D_position(H3DPOBJECT obj, F32 *x, F32 *y, F32 *z);
DXDEC void AILCALL AIL_start_3D_sample(H3DSAMPLE s);
DXDEC void AILCALL AIL_stop_3D_sample(H3DSAMPLE s);
DXDEC void AILCALL AIL_resume_3D_sample(H3DSAMPLE s);
DXDEC void AILCALL AIL_end_3D_sample(H3DSAMPLE s);
DXDEC U32 AILCALL AIL_3D_sample_status(H3DSAMPLE s);
DXDEC void AILCALL AIL_set_3D_sample_volume(H3DSAMPLE s, F32 volume);
DXDEC F32 AILCALL AIL_3D_sample_volume(H3DSAMPLE s);
DXDEC void AILCALL AIL_set_3D_sample_distances(H3DSAMPLE s, F32 maxDist, F32 minDist);
DXDEC S32 AILCALL AIL_3D_sample_playback_rate(H3DSAMPLE s);
DXDEC void AILCALL AIL_set_3D_sample_playback_rate(H3DSAMPLE s, S32 playbackRate);
DXDEC U32 AILCALL AIL_3D_sample_offset(H3DSAMPLE s);
DXDEC void AILCALL AIL_set_3D_sample_offset(H3DSAMPLE s, U32 offset);
DXDEC U32 AILCALL AIL_3D_sample_length(H3DSAMPLE s);
DXDEC void AILCALL AIL_set_3D_sample_loop_count(H3DSAMPLE s, U32 loops);
DXDEC void AILCALL AIL_set_3D_sample_effects_level(H3DSAMPLE s, F32 effectsLevel);
DXDEC S32 AILCALL AIL_set_3D_sample_preference(H3DSAMPLE s, const char *name, const void *val);

#ifdef __cplusplus
}
#endif

#endif
