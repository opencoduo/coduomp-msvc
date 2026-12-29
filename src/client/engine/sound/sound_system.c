#include "reference_static_assert.h"
#include "reference_client_crt.h"
#include "sound_system.h"

#include "../client/cgame.h"
#include "../math/vector_math.h"
#include "math/vector_macros.h"
#include "qcommon/hunk.h"
#include "qcommon/com_sprintf.h"
#include "qcommon/q_string.h"
#include "../platform/crt_boundary.h"
#include "../system_fatal.h"
#include "../ui/ui_module_loader.h"

#include <windows.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)

enum {
    AUDIO_FILE_OPEN_FAILED = -1,
    AUDIO_FILE_OPEN_FAILURE_RESULT = 0
};

typedef enum audioFileSeekOrigin_e {
    AUDIO_FILE_SEEK_END = 0,
    AUDIO_FILE_SEEK_SET = 1,
    AUDIO_FILE_SEEK_CURRENT = 2
} audioFileSeekOrigin_t;

typedef enum engineFileSeekOrigin_e {
    ENGINE_FILE_SEEK_SET = 0,
    ENGINE_FILE_SEEK_CURRENT = 1,
    ENGINE_FILE_SEEK_END = 2
} engineFileSeekOrigin_t;

enum {
    AUDIO_ALLOCATION_SIZE_ALIGNMENT = 4,
    AUDIO_HUNK_ALIGNMENT = 32,
    MSS_EFFECT_ID_LIMIT = 1024,
    MSS_MUSIC_BACKGROUND_INDEX = 0,
    MSS_AMBIENT_BACKGROUND_FIRST_INDEX = 1,
    MSS_AMBIENT_BACKGROUND_SECOND_INDEX = 2,
    MSS_AMBIENT_BACKGROUND_INITIAL_INDEX =
        MSS_AMBIENT_BACKGROUND_SECOND_INDEX,
    MSS_BACKGROUND_FADE_IMMEDIATE_MSEC = 0,
    AUDIO_CHANNEL_COUNT_MONO = 1,
    AUDIO_CHANNEL_COUNT_STEREO = 2,
    AUDIO_SAMPLE_BITS_IMA_ADPCM = 4,
    AUDIO_SAMPLE_BITS_8 = 8,
    AUDIO_SAMPLE_BITS_16 = 16,
    AUDIO_WAVE_FORMAT_PCM = 1,
    AUDIO_WAVE_FORMAT_IMA_ADPCM = 17,
    MSS_RAW_MINIMUM_BUFFER_SIZE = 8192,
    MSS_ROOM_TYPE_COUNT = 26,
    MSS_SOUND_CPU_WARNING_THRESHOLD_PERCENT = 2,
    MSS_SOUND_CPU_WARNING_ENTRY = 2,
    MSS_SOUND_CPU_WARNING_DURATION_MSEC = 3000,
    MSS_ENVIRONMENT_FADE_IMMEDIATE_MSEC = 0,
    AUDIO_WAV_INFO_INVALID = 0,
    AUDIO_PROCESS_SINGLE_BUFFER = 1,
    MSS_LIGHT_VIS_COMPILE_AND_QUIT_MODE = 2,
    AUDIO_STARTUP_FAILED = 0,
    MSS_EAX_DRY_ROOM_LEVEL = -10000,
    MSS_EAX_ROOM_ID_INVALID = 65535,
    MSS_EAX_RESULT_OK = 0,
    MSS_EAX_ENVIRONMENT_NONE = 0,
    MSS_EAX_LISTENER_ID = 0,
    MSS_EAX_SOURCE_ID = 0,
    EAX_SOURCE_PROPERTIES_SIZE = 112,
    EAX_MATERIAL_PROPERTIES_SIZE = 16,
    MSS_EAL_SOURCE_PATH = 0,
    MSS_EAL_SOURCE_MEMORY = 2,
    MSS_EAL_FILE_READ_FAILED = -1
};

typedef uint32_t (__stdcall *eax_manager_release_method_t)(
    eax_manager_t *manager);
typedef int32_t (__stdcall *eax_manager_query_interface_method_t)(
    eax_manager_t *manager, const void *interfaceId, void **outInterface);
typedef uint32_t (__stdcall *eax_manager_add_ref_method_t)(
    eax_manager_t *manager);
typedef int32_t (__stdcall *eax_manager_load_environment_method_t)(
    eax_manager_t *manager, const void *source, int32_t sourceType);
typedef int32_t (__stdcall *eax_manager_clear_environment_method_t)(
    eax_manager_t *manager, int32_t environmentId);
typedef int32_t (__stdcall *eax_manager_get_loaded_data_size_method_t)(
    eax_manager_t *manager, uint32_t *outSizeBytes,
    uint32_t unusedArgument);
typedef int32_t (__stdcall *eax_manager_get_listener_position_method_t)(
    eax_manager_t *manager, vec3_t outPosition);
typedef int32_t (__stdcall *eax_manager_find_named_id_method_t)(
    eax_manager_t *manager, const char *name, int32_t *outId);
typedef int32_t (__stdcall *eax_manager_get_source_properties_method_t)(
    eax_manager_t *manager, int32_t sourceId,
    uint8_t outProperties[EAX_SOURCE_PROPERTIES_SIZE]);
typedef int32_t (__stdcall *eax_manager_get_source_position_count_method_t)(
    eax_manager_t *manager, int32_t sourceId, int32_t *outPositionCount);
typedef int32_t (__stdcall *eax_manager_get_source_position_method_t)(
    eax_manager_t *manager, int32_t sourceId, int32_t positionIndex,
    vec3_t outPosition);
typedef int32_t (__stdcall *eax_manager_get_material_properties_method_t)(
    eax_manager_t *manager, int32_t materialId,
    uint8_t outProperties[EAX_MATERIAL_PROPERTIES_SIZE]);

/* Creative EAX 3 listener-property carrier consumed by Miles' "EAX all
 * parameters" preference. The Windows engine passes 112 bytes and explicitly
 * overwrites airAbsorptionHF at +92 before crossing the Miles boundary. */
typedef struct eax_listener_properties_s {
    uint32_t environment;
    float environmentSize;
    float environmentDiffusion;
    int32_t room;
    int32_t roomHF;
    int32_t roomLF;
    float decayTime;
    float decayHFRatio;
    float decayLFRatio;
    int32_t reflections;
    float reflectionsDelay;
    vec3_t reflectionsPan;
    int32_t reverb;
    float reverbDelay;
    vec3_t reverbPan;
    float echoTime;
    float echoDepth;
    float modulationTime;
    float modulationDepth;
    float airAbsorptionHF;
    float hfReference;
    float lfReference;
    float roomRolloffFactor;
    uint32_t flags;
} eax_listener_properties_t;

/* EAXMan's source-position query receives a final 28-byte work record. The
 * bundled DLL copies the queried position into +0x00 but CoDUOMP never reads
 * it. CoDUOMP passes the addresses of +0x0c..+0x14 as the occlusion outputs
 * (UpdateEAXBuffer 0x0045725a..0x0045726d: workspace at frame +0x14, outputs
 * at +0x20/+0x24/+0x28) and initializes scale at +0x18, which the bundled
 * EaxMan.dll never reads. */
typedef struct eax_source_query_workspace_s {
    vec3_t queriedPosition; /* manager output; unused by CoDUOMP.exe */
    int32_t occlusion;
    float occlusionLFRatio;
    float occlusionRoomRatio;
    float scale; /* written but otherwise unused by CoDUOMP.exe */
} eax_source_query_workspace_t;

typedef int32_t (__stdcall *eax_manager_get_environment_method_t)(
    eax_manager_t *manager, int32_t environmentId,
    eax_listener_properties_t *properties);
typedef int32_t (__stdcall *eax_manager_query_listener_method_t)(
    eax_manager_t *manager, int32_t listenerId, const vec3_t position,
    int32_t *environmentId, qboolean updateState);
typedef int32_t (__stdcall *eax_manager_query_source_method_t)(
    eax_manager_t *manager, int32_t sourceId, const vec3_t position,
    int32_t *obstruction, float *obstructionLFRatio,
    int32_t *occlusion, float *occlusionLFRatio,
    float *occlusionRoomRatio, eax_source_query_workspace_t *workspace,
    qboolean updateState);

REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, __alignof(eax_listener_properties_t) == 0x04,
               "i386 EAX listener-properties alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, environment) == 0x00,
               "i386 EAX environment offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->environment) == 0x04,
               "i386 EAX environment extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, environmentSize) == 0x04,
               "i386 EAX environment-size offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->environmentSize) == 0x04,
               "i386 EAX environment-size extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, environmentDiffusion) == 0x08,
               "i386 EAX environment-diffusion offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->environmentDiffusion) == 0x04,
               "i386 EAX environment-diffusion extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, room) == 0x0c,
               "i386 EAX room offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->room) == 0x04,
               "i386 EAX room extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, roomHF) == 0x10,
               "i386 EAX room-HF offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->roomHF) == 0x04,
               "i386 EAX room-HF extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, roomLF) == 0x14,
               "i386 EAX room-LF offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->roomLF) == 0x04,
               "i386 EAX room-LF extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, decayTime) == 0x18,
               "i386 EAX decay-time offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->decayTime) == 0x04,
               "i386 EAX decay-time extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, decayHFRatio) == 0x1c,
               "i386 EAX decay-HF ratio offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->decayHFRatio) == 0x04,
               "i386 EAX decay-HF ratio extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, decayLFRatio) == 0x20,
               "i386 EAX decay-LF ratio offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->decayLFRatio) == 0x04,
               "i386 EAX decay-LF ratio extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, reflections) == 0x24,
               "i386 EAX reflections offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->reflections) == 0x04,
               "i386 EAX reflections extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, reflectionsDelay) == 0x28,
               "i386 EAX reflections-delay offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->reflectionsDelay) == 0x04,
               "i386 EAX reflections-delay extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, reflectionsPan) == 0x2c,
               "i386 EAX reflections-pan offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->reflectionsPan) == 0x0c,
               "i386 EAX reflections-pan extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, reverb) == 0x38,
               "i386 EAX reverb offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->reverb) == 0x04,
               "i386 EAX reverb extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, reverbDelay) == 0x3c,
               "i386 EAX reverb-delay offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->reverbDelay) == 0x04,
               "i386 EAX reverb-delay extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, reverbPan) == 0x40,
               "i386 EAX reverb-pan offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->reverbPan) == 0x0c,
               "i386 EAX reverb-pan extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, echoTime) == 0x4c,
               "i386 EAX echo-time offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->echoTime) == 0x04,
               "i386 EAX echo-time extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, echoDepth) == 0x50,
               "i386 EAX echo-depth offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->echoDepth) == 0x04,
               "i386 EAX echo-depth extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, modulationTime) == 0x54,
               "i386 EAX modulation-time offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->modulationTime) == 0x04,
               "i386 EAX modulation-time extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, modulationDepth) == 0x58,
               "i386 EAX modulation-depth offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->modulationDepth) == 0x04,
               "i386 EAX modulation-depth extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, airAbsorptionHF) == 0x5c,
               "i386 EAX air-absorption offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->airAbsorptionHF) == 0x04,
               "i386 EAX air-absorption extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, hfReference) == 0x60,
               "i386 EAX HF-reference offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->hfReference) == 0x04,
               "i386 EAX HF-reference extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, lfReference) == 0x64,
               "i386 EAX LF-reference offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->lfReference) == 0x04,
               "i386 EAX LF-reference extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, roomRolloffFactor) == 0x68,
               "i386 EAX room-rolloff offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->roomRolloffFactor) == 0x04,
               "i386 EAX room-rolloff extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_listener_properties_t, flags) == 0x6c,
               "i386 EAX flags offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_listener_properties_t *)0)->flags) == 0x04,
               "i386 EAX flags extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(eax_listener_properties_t) == 0x70,
               "original i386 EAX listener-properties size changed");

REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, __alignof(eax_source_query_workspace_t) == 0x04,
               "i386 EAX source-workspace alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_source_query_workspace_t, queriedPosition) == 0x00,
               "i386 EAX source-workspace position offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_source_query_workspace_t *)0)->queriedPosition) == 0x0c,
               "i386 EAX source-workspace position extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_source_query_workspace_t, occlusion) == 0x0c,
               "i386 EAX source-workspace occlusion offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_source_query_workspace_t, scale) == 0x18,
               "i386 EAX source-workspace scale offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_source_query_workspace_t *)0)->scale) == 0x04,
               "i386 EAX source-workspace scale extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(eax_source_query_workspace_t) == 0x1c,
               "original i386 EAX source-workspace size changed");

/* Complete CoDUOMP-visible EAXMan COM vtable prefix. EaxMan.dll's table at RVA
 * 0x0000e188 proves all eighteen slots; its method bodies prove the semantic
 * names below even for methods that the engine never calls. */
typedef struct eax_manager_vtable_s {
    eax_manager_query_interface_method_t queryInterface;
    eax_manager_add_ref_method_t addRef;
    eax_manager_release_method_t release;
    /* EaxMan.dll RVA 0x000016a0 sums loaded EAL dynamic allocations. The
     * bundled DLL ignores the final argument; its public parameter identity
     * remains unknown. Unused by CoDUOMP.exe. */
    eax_manager_get_loaded_data_size_method_t getLoadedDataSize;
    eax_manager_load_environment_method_t loadEnvironment;
    eax_manager_clear_environment_method_t clearEnvironment;
    /* EaxMan.dll RVA 0x00002530. */
    eax_manager_get_listener_position_method_t
        getListenerPosition; /* unused by CoDUOMP.exe */
    /* EaxMan.dll RVA 0x000025f0. */
    eax_manager_find_named_id_method_t
        findSourceId; /* unused by CoDUOMP.exe */
    /* EaxMan.dll RVA 0x00002610. */
    eax_manager_get_source_properties_method_t
        getSourceProperties; /* unused by CoDUOMP.exe */
    /* EaxMan.dll RVA 0x00002680. */
    eax_manager_get_source_position_count_method_t
        getSourcePositionCount; /* unused by CoDUOMP.exe */
    /* EaxMan.dll RVA 0x000026d0. */
    eax_manager_get_source_position_method_t
        getSourcePosition; /* unused by CoDUOMP.exe */
    /* EaxMan.dll RVA 0x00002560. */
    eax_manager_find_named_id_method_t
        findEnvironmentId; /* unused by CoDUOMP.exe */
    eax_manager_get_environment_method_t getEnvironment;
    /* EaxMan.dll RVA 0x00002750. */
    eax_manager_find_named_id_method_t
        findMaterialId; /* unused by CoDUOMP.exe */
    /* EaxMan.dll RVA 0x00002770. */
    eax_manager_get_material_properties_method_t
        getMaterialProperties; /* unused by CoDUOMP.exe */
    /* EaxMan.dll RVA 0x000027f0. */
    eax_manager_find_named_id_method_t
        findGeometryId; /* unused by CoDUOMP.exe */
    eax_manager_query_listener_method_t queryListener;
    eax_manager_query_source_method_t querySource;
} eax_manager_vtable_t;

/* Engine-visible COM interface prefix only. EaxMan.dll allocates the concrete
 * 0x484-byte implementation; CoDUOMP only dereferences this leading vtable. */
struct eax_manager_s {
    const eax_manager_vtable_t *vtable;
};

REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, __alignof(eax_manager_vtable_t) == 0x04,
               "i386 EAX manager-vtable alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, queryInterface) == 0x00,
               "i386 EAX QueryInterface slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->queryInterface) == 0x04,
               "i386 EAX QueryInterface slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, addRef) == 0x04,
               "i386 EAX AddRef slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->addRef) == 0x04,
               "i386 EAX AddRef slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, release) == 0x08,
               "i386 EAX Release slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->release) == 0x04,
               "i386 EAX Release slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, getLoadedDataSize) == 0x0c,
               "i386 EAX loaded-data-size slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->getLoadedDataSize) == 0x04,
               "i386 EAX loaded-data-size slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, loadEnvironment) == 0x10,
               "i386 EAX load-environment slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->loadEnvironment) == 0x04,
               "i386 EAX load-environment slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, clearEnvironment) == 0x14,
               "i386 EAX clear-environment slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->clearEnvironment) == 0x04,
               "i386 EAX clear-environment slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, getListenerPosition) == 0x18,
               "i386 EAX listener-position slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->getListenerPosition) == 0x04,
               "i386 EAX listener-position slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, findSourceId) == 0x1c,
               "i386 EAX source-lookup slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->findSourceId) == 0x04,
               "i386 EAX source-lookup slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, getSourceProperties) == 0x20,
               "i386 EAX source-properties slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->getSourceProperties) == 0x04,
               "i386 EAX source-properties slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, getSourcePositionCount) == 0x24,
               "i386 EAX source-position-count slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->getSourcePositionCount) == 0x04,
               "i386 EAX source-position-count slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, getSourcePosition) == 0x28,
               "i386 EAX source-position slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->getSourcePosition) == 0x04,
               "i386 EAX source-position slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, findEnvironmentId) == 0x2c,
               "i386 EAX environment-lookup slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->findEnvironmentId) == 0x04,
               "i386 EAX environment-lookup slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, getEnvironment) == 0x30,
               "i386 EAX get-environment slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->getEnvironment) == 0x04,
               "i386 EAX get-environment slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, findMaterialId) == 0x34,
               "i386 EAX material-lookup slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->findMaterialId) == 0x04,
               "i386 EAX material-lookup slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, getMaterialProperties) == 0x38,
               "i386 EAX material-properties slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->getMaterialProperties) == 0x04,
               "i386 EAX material-properties slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, findGeometryId) == 0x3c,
               "i386 EAX geometry-lookup slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->findGeometryId) == 0x04,
               "i386 EAX geometry-lookup slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, queryListener) == 0x40,
               "i386 EAX query-listener slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->queryListener) == 0x04,
               "i386 EAX query-listener slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_vtable_t, querySource) == 0x44,
               "i386 EAX query-source slot changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_vtable_t *)0)->querySource) == 0x04,
               "i386 EAX query-source slot extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(eax_manager_vtable_t) == 0x48,
               "original i386 EAX manager-vtable prefix size changed");

REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, __alignof(eax_manager_t) == 0x04,
               "i386 EAX manager-interface alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(eax_manager_t, vtable) == 0x00,
               "i386 EAX manager vtable-pointer offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((eax_manager_t *)0)->vtable) == 0x04,
               "i386 EAX manager vtable-pointer extent changed");

typedef int32_t (__stdcall *eax_manager_create_t)(
    eax_manager_t **outManager);

/* Source literal 0.8f at CoDUOMP.exe 0x005b9c20 (0x3f4ccccd). */
#define MSS_ALIAS_VOLUME_SCALE 0.800000011920929f
#define MSS_DRY_REVERB_LEVEL 0.0f
#define MSS_SILENT_VOLUME 0.0f
#define MSS_FULL_VOLUME 1.0f
/* Exact 1/32768 float at CoDUOMP.exe 0x005b9b68 (0x38000000). */
#define MSS_RANDOM_UNIT 0.000030517578125f
/* Packed negative blend values encode pitch percent in their whole part. */
#define MSS_ENCODED_PITCH_PERCENT_SCALE 0.009999999776482582f
/* Exact 1.25f at CoDUOMP.exe 0x005b9d78 (0x3fa00000). */
#define MSS_OVERLAY_VOLUME_SCALE 1.25f

typedef enum audioDigitalFormat_e {
    AUDIO_DIGITAL_FORMAT_8_BIT = 1,
    AUDIO_DIGITAL_FORMAT_16_BIT = 2
} audio_digital_format_t;

/* Raw private savegame payloads written and read by the paired MSS channel and
 * environment routines. The original passes each complete record to
 * MSS_Write/MSS_Read, and the restart paths consume every field below; none
 * of these four records has padding. */
typedef struct mss_3d_channel_save_s {
    float startFraction;
    float aliasPitchScale;
    float logicalVolume;
    vec3_t position;
} mss_3d_channel_save_t;

typedef struct mss_2d_channel_save_s {
    float startFraction;
    float aliasPitchScale;
    float logicalVolume;
    float pan;
} mss_2d_channel_save_t;

typedef struct mss_stream_channel_save_s {
    float startFraction;
    int32_t basePlaybackRate;
    float logicalVolume;
    float relativeVolume;
    float pan;
    vec3_t position;
} mss_stream_channel_save_t;


REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, __alignof(mss_3d_channel_save_t) == 0x04,
               "i386 MSS 3D-channel save alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_3d_channel_save_t, startFraction) == 0x00,
               "i386 MSS 3D-channel start-fraction offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_3d_channel_save_t *)0)->startFraction) == 0x04,
               "i386 MSS 3D-channel start-fraction extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_3d_channel_save_t, aliasPitchScale) == 0x04,
               "i386 MSS 3D-channel pitch offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_3d_channel_save_t *)0)->aliasPitchScale) == 0x04,
               "i386 MSS 3D-channel pitch extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_3d_channel_save_t, logicalVolume) == 0x08,
               "i386 MSS 3D-channel volume offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_3d_channel_save_t *)0)->logicalVolume) == 0x04,
               "i386 MSS 3D-channel volume extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_3d_channel_save_t, position) == 0x0c,
               "i386 MSS 3D-channel position offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_3d_channel_save_t *)0)->position) == 0x0c,
               "i386 MSS 3D-channel position extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(mss_3d_channel_save_t) == 0x18,
               "i386 MSS 3D-channel save size changed");

REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, __alignof(mss_2d_channel_save_t) == 0x04,
               "i386 MSS 2D-channel save alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_2d_channel_save_t, startFraction) == 0x00,
               "i386 MSS 2D-channel start-fraction offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_2d_channel_save_t *)0)->startFraction) == 0x04,
               "i386 MSS 2D-channel start-fraction extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_2d_channel_save_t, aliasPitchScale) == 0x04,
               "i386 MSS 2D-channel pitch offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_2d_channel_save_t *)0)->aliasPitchScale) == 0x04,
               "i386 MSS 2D-channel pitch extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_2d_channel_save_t, logicalVolume) == 0x08,
               "i386 MSS 2D-channel volume offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_2d_channel_save_t *)0)->logicalVolume) == 0x04,
               "i386 MSS 2D-channel volume extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_2d_channel_save_t, pan) == 0x0c,
               "i386 MSS 2D-channel pan offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_2d_channel_save_t *)0)->pan) == 0x04,
               "i386 MSS 2D-channel pan extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(mss_2d_channel_save_t) == 0x10,
               "i386 MSS 2D-channel save size changed");

REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, __alignof(mss_stream_channel_save_t) == 0x04,
               "i386 MSS stream-channel save alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_stream_channel_save_t, startFraction) == 0x00,
               "i386 MSS stream start-fraction offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_stream_channel_save_t *)0)->startFraction) == 0x04,
               "i386 MSS stream start-fraction extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_stream_channel_save_t, basePlaybackRate) == 0x04,
               "i386 MSS stream playback-rate offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_stream_channel_save_t *)0)->basePlaybackRate) == 0x04,
               "i386 MSS stream playback-rate extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_stream_channel_save_t, logicalVolume) == 0x08,
               "i386 MSS stream volume offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_stream_channel_save_t *)0)->logicalVolume) == 0x04,
               "i386 MSS stream volume extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_stream_channel_save_t, relativeVolume) == 0x0c,
               "i386 MSS stream sample-volume offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_stream_channel_save_t *)0)->relativeVolume) == 0x04,
               "i386 MSS stream sample-volume extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_stream_channel_save_t, pan) == 0x10,
               "i386 MSS stream pan offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_stream_channel_save_t *)0)->pan) == 0x04,
               "i386 MSS stream pan extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, offsetof(mss_stream_channel_save_t, position) == 0x14,
               "i386 MSS stream position offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(((mss_stream_channel_save_t *)0)->position) == 0x0c,
               "i386 MSS stream position extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_sound_sound_system, __LINE__, sizeof(mss_stream_channel_save_t) == 0x20,
               "i386 MSS stream-channel save size changed");


/* The stock cvar names are retained. In this context the mss_ prefix is the
 * historical audio-engine namespace, not a claim that every backend is Miles. */
cvar_t *mss_stereo;                       /* original 0x0491cd50 */
cvar_t *mss_bits;                         /* original 0x0491cd58 */
cvar_t *mss_khz;                          /* original 0x0491cd5c */
cvar_t *mss_q3fs;                         /* original 0x0491cd80 */
cvar_t *mss_errorOnMissing;               /* original 0x0491cd54 */
cvar_t *mss_3d_provider;                  /* original 0x0491cd68 */
cvar_t *mss_volume;                       /* original 0x0491cd64 */
cvar_t *mss_roomtype;                     /* original 0x0491cd78 */
cvar_t *mss_wetlevel;                     /* original 0x0491cd7c */
/* mss_eaxObject, mss_eaxLib, mss_eaxEnvironmentSet and mss_eaxSupported: names order-chosen (no source name known)
 * so the snd_miles common group lays out in retail order. */
eax_manager_t *mss_eaxObject;            /* original 0x0491cd60 */
HMODULE mss_eaxLib;                     /* original 0x0491cd70 */
qboolean mss_eaxEnvironmentSet;        /* original 0x0491cd74 */
int32_t mss_eaxRoomId;                    /* original 0x0491cd6c */
qboolean mss_eaxApplyObstruction = qtrue; /* original 0x005ca2dc */
qboolean mss_eaxApplyOcclusion = qtrue;   /* original 0x005ca2e0 */
qboolean mss_eaxApplyListener = qtrue;    /* original 0x005ca2e4 */
qboolean mss_eaxSupported;                /* original 0x0491cd84 */
/* snd_miles region 2 in declaration order: the EAX map name 0x0389fd70, then the underwater flag 0x0389fdb0. */
char mss_eaxMapName[MAX_QPATH] = {0};
qboolean mss_underwaterEffectActive = qfalse;

MssLocal milesGlob; /* original 0x009cbeb8 */

enum {
    MSS_SAVED_EFFECT_ID_BYTE_COUNT = sizeof(int16_t),
    /* Alias-table indices are held in ints and saved as their low 16 bits. */
    MSS_SAVED_ALIAS_INDEX_BYTE_COUNT = sizeof(uint16_t),
    MSS_SAVED_ALIAS_CHANNEL_BYTE_COUNT = sizeof(uint8_t),
    MSS_SAVED_CHANNEL_INFO_BYTE_COUNT =
        MSS_SAVED_EFFECT_ID_BYTE_COUNT +
        MSS_SAVED_ALIAS_CHANNEL_BYTE_COUNT +
        sizeof(int32_t) + sizeof(float) + sizeof(float) + sizeof(vec3_t)
};
/* Source: CoDUOMP.exe 0x00456be0..0x00456d07.
 * Name and source-level loop structure: exact same-module Mac symbol
 * MSS_GetSoundOverlay3D. The original queries the current Miles position
 * even though the optimized Win32 body does not retain it in the overlay.
 * Retail stores relativeVolume and both rate conversions to binary32 before
 * reloading them (0x00456c94, 0x00456cd4), the float-consistent shape. */
/* Source: CoDUOMP.exe 0x00451cf0..0x0045203f.
 * Name: exact same-module Mac symbol MSS_StartAlias3DSample. The register
 * parameters are ordered alias, position, result pointer for retail's
 * EDX/ECX/EAX arguments (0x00451cf7..0x00451cfe, caller 0x00455d06). Distance attenuation is
 * performed by the game before Miles receives the volume; Miles gets equal
 * minimum/maximum distances so it does not apply a second rolloff. The stored
 * channel rate remains the sound file's base rate, while the handle receives
 * the pitch- and global-scale-adjusted rate. Returns the non-looping duration
 * in milliseconds, or zero for a loop or allocation failure. Retail is the
 * float-consistent shape: every float assignment is stored and reloaded and
 * the distance calls _CIsqrt and is stored twice (0x00451d9a..0x00451dc5).
 * MSS_Attenuate is inlined and shares the distance slot (0x00451dc9..0x00451e21). */
/* Source: CoDUOMP.exe 0x00452870..0x004529ec.
 * Name and source parameter order: exact same-module Mac symbol
 * MSS_PlaySoundAlias_Internal. The Mac body preserves the source calls to
 * MSS_IsAliasChannel3D and VectorDistanceSquared that MSVC inlined. A loop
 * that was successfully continued returns zero; only a newly started loaded
 * sample or stream supplies the function result. Retail stores the blended
 * maximum distance and the listener delta before the z,y,x squared length
 * (0x004528c2..0x00452906), the /Op shape of the inlined distance helper. */
/* Source: CoDUOMP.exe 0x004541d0..0x0045438e.
 * Name and helper structure: exact same-module Mac symbol
 * MSS_Update3DChannel. The ordinary alias-blended distance attenuation is
 * followed by master/slave ducking, alias-channel volume, and global volume. */

/* Source: CoDUOMP.exe 0x004508c0..0x004508d8.
 * Name: exact same-module Mac symbol StripExtension. This translation-unit
 * duplicate has the same instructions as Com_StripExtension at 0x0044f330;
 * it is retained because both bodies independently exist in the executable. */
void StripExtension(const char *input, char *output)
{
    while (*input != '\0' && *input != '.')
        *output++ = *input++;
    *output = '\0';
}

/* Source: CoDUOMP.exe 0x004508e0..0x004508ef.
 * Name: exact same-module Mac symbol MSS_Alloc. Miles rounds requests to four
 * bytes before taking 32-byte-aligned permanent hunk storage. */
void *MSS_Alloc(size_t size)
{
    const size_t alignedSize =
        (size + AUDIO_ALLOCATION_SIZE_ALIGNMENT - 1u) &
        ~(size_t)(AUDIO_ALLOCATION_SIZE_ALIGNMENT - 1u);
    return Hunk_AllocInternal(alignedSize);
}

/* Source: CoDUOMP.exe 0x004508f0. Name: exact same-module Mac symbol MSS_Free.
 * Miles allocations come from the permanent hunk, so individual frees are
 * intentionally no-ops. */
void MSS_Free(void *memory)
{
    (void)memory;
}

/* Source: CoDUOMP.exe 0x00450900..0x00450922.
 * Name and callback role: exact same-module Mac symbol MSS_FileOpenCallback;
 * the function-pointer position is proven by audio_set_file_callbacks at
 * 0x004551ea. Miles receives zero rather than the engine's -1 open failure. */
int32_t AILCALLBACK MSS_FileOpenCallback(const char *filename,
                                             int32_t *fileHandle)
{
    const int32_t fileSize = FS_FOpenFileRead_Internal(
        filename, fileHandle, qtrue, qtrue);
    return fileSize == AUDIO_FILE_OPEN_FAILED
               ? AUDIO_FILE_OPEN_FAILURE_RESULT
               : fileSize;
}

/* Source: CoDUOMP.exe 0x00450930..0x0045093d.
 * Name and callback role: exact same-module Mac symbol MSS_FileCloseCallback. */
void AILCALLBACK MSS_FileCloseCallback(int32_t fileHandle)
{
    FS_FCloseFile(fileHandle);
}

/* Source: CoDUOMP.exe 0x00450940..0x004509b9.
 * Name and callback role: exact same-module Mac symbol MSS_FileSeekCallback.
 * Miles' origin values are reordered into the engine/CRT SEEK_SET/CUR/END
 * values before seeking; the original then inlines FS_FTell. */
int32_t AILCALLBACK MSS_FileSeekCallback(int32_t fileHandle,
                                             int32_t offset, int32_t origin)
{
    engineFileSeekOrigin_t engineOrigin;
    switch ((audioFileSeekOrigin_t)origin) {
    case AUDIO_FILE_SEEK_END:
        engineOrigin = ENGINE_FILE_SEEK_END;
        break;
    case AUDIO_FILE_SEEK_SET:
        engineOrigin = ENGINE_FILE_SEEK_SET;
        break;
    case AUDIO_FILE_SEEK_CURRENT:
        engineOrigin = ENGINE_FILE_SEEK_CURRENT;
        break;
    default:
        return 0;
    }

    (void)FS_Seek(fileHandle, offset, engineOrigin);
    return FS_FTell(fileHandle);
}

/* Source: CoDUOMP.exe 0x004509c0..0x004509d9.
 * Name and callback role: exact same-module Mac symbol MSS_FileReadCallback. */
int32_t AILCALLBACK MSS_FileReadCallback(int32_t fileHandle, void *buffer,
                                             int32_t byteCount)
{
    return FS_Read(buffer, byteCount, fileHandle);
}

/* Source: CoDUOMP.exe 0x004509e0. This unreferenced compiler leaf consists
 * only of RET. It has no direct code/data xrefs and no named Mac counterpart,
 * so its source identity remains honestly unresolved. */
void FUN_004509e0(void)
{
}

/* Source: CoDUOMP.exe 0x004509f0..0x00450b20.
 * Name: exact same-module Mac symbol MSS_Init2D. The Miles digital-format
 * argument is its 1/2 format enum, while milesGlob.sampleBits retains the human
 * 8/16-bit value used by the rest of the sound state. */
qboolean MSS_Init2D(void)
{
    int32_t sampleRate;
    audio_digital_format_t sampleFormat;
    int32_t channelCount;
    const char *channelLayout;
    int32_t sampleBits;
    switch (mss_khz->integer) {
    case 11:
        sampleRate = 11025;
        break;
    case 44:
        sampleRate = 44100;
        break;
    default:
        Com_Printf("invalid value %i for mss_khz, using 22 khz instead\n",
                   mss_khz->integer);
        /* fall through */
    case 22:
        sampleRate = 22050;
        break;
    }

    switch (mss_bits->integer) {
    case 8:
        sampleFormat = AUDIO_DIGITAL_FORMAT_8_BIT;
        break;
    default:
        Com_Printf(
            "invalid value %i for mss_bits (should be 8 or 16), using 16 instead\n",
            mss_bits->integer);
        /* fall through */
    case 16:
        sampleFormat = AUDIO_DIGITAL_FORMAT_16_BIT;
        break;
    }

    channelCount = mss_stereo->integer != 0 ? 2 : 1;
    channelLayout = channelCount == 2 ? "stereo" : "mono";
    sampleBits = (int32_t)sampleFormat * 8;
    Com_Printf("Attempting %i kHz %i bit %s sound\n", sampleRate / 1000,
               sampleBits, channelLayout);

    AIL_set_preference(DIG_MIXER_CHANNELS,
                             MSS_TOTAL_CHANNEL_COUNT);
    milesGlob.digitalDriver = AIL_open_digital_driver(
        sampleRate, sampleFormat, channelCount, 0);
    if (milesGlob.digitalDriver == NULL) {
        Com_Printf("couldn't initialize 2D provider: %s\n", AIL_last_error());
        return qfalse;
    }

    milesGlob.channelCount2D = MSS_2D_CHANNEL_CAPACITY;
    milesGlob.streamChannelCount = MSS_STREAM_CHANNEL_CAPACITY;
    milesGlob.sampleRate = sampleRate;
    milesGlob.sampleBits = sampleBits;
    milesGlob.channelCount = channelCount;
    milesGlob.playbackRateScale = 1.0f;

    /* Apparent original-source bug: retail passes no arguments for the three
     * %i conversions. */
    Com_Printf("2D provider initialized at %i %i %i\n");
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00450b30..0x00450d69.
 * Name: exact same-module Mac symbol MSS_Init3DProvider. Miles HPROVIDER and
 * HPROENUM are 32-bit API handles rather than host pointers. The distance
 * factor literal is the exact float encoded by 0x3cd013a9; it represents
 * 0.0254 metres per inch. */
qboolean MSS_Init3DProvider(const char *preferredProviderName,
                            qboolean listProviders)
{
    HPROENUM enumerator;
    HPROVIDER requestedProvider;
    HPROVIDER fallbackProvider;
    HPROVIDER enumeratedProvider;
    char *enumeratedName;
    int32_t eaxRoomLowFrequency = 0;

    if (listProviders)
        Com_Printf("available 3D providers:\n");

    requestedProvider = 0;
    fallbackProvider = 0;
    enumerator = HPROENUM_FIRST;
    while (AIL_enumerate_3D_providers(
               &enumerator, &enumeratedProvider, &enumeratedName)) {
        if (listProviders)
            Com_Printf("  %s\n", enumeratedName);
        if (stricmp(enumeratedName, preferredProviderName) == 0)
            requestedProvider = enumeratedProvider;
        if (stricmp(enumeratedName, AUDIO_BACKEND_MILES_PROVIDER_NAME) == 0)
            fallbackProvider = enumeratedProvider;
    }

    milesGlob.provider3D = 0;
    if (requestedProvider != 0) {
        if (AIL_open_3D_provider(requestedProvider) == M3D_NOERR) {
            Com_Printf("using 3D provider '%s'\n", preferredProviderName);
            milesGlob.provider3D = requestedProvider;
        } else {
            Com_Printf("couldn't open 3D provider '%s': %s\n",
                       preferredProviderName, AIL_last_error());
        }
    }

    if (milesGlob.provider3D == 0) {
        if (fallbackProvider == 0 || fallbackProvider == requestedProvider)
            return qfalse;

        if (preferredProviderName[0] != '\0' &&
            stricmp(preferredProviderName, AUDIO_BACKEND_MILES_PROVIDER_NAME) != 0) {
            Com_Printf(
                "trying to use 'Miles Fast 2D Positional Audio' instead of '%s'\n",
                preferredProviderName);
        }

        if (AIL_open_3D_provider(fallbackProvider) == M3D_NOERR) {
            Com_Printf("using 3D provider '%s'\n", AUDIO_BACKEND_MILES_PROVIDER_NAME);
            milesGlob.provider3D = fallbackProvider;
            Cvar_Set("mss_3d_provider", AUDIO_BACKEND_MILES_PROVIDER_NAME);
        } else {
            Com_Printf("couldn't open 3D provider '%s': %s\n",
                       AUDIO_BACKEND_MILES_PROVIDER_NAME, AIL_last_error());
        }
        if (milesGlob.provider3D == 0)
            return qfalse;
    }

    AIL_3D_provider_attribute(
        milesGlob.provider3D, "Maximum supported samples", &milesGlob.max3DChannels);
    if (milesGlob.max3DChannels > MSS_3D_CHANNEL_CAPACITY)
        milesGlob.max3DChannels = MSS_3D_CHANNEL_CAPACITY;
    Com_Printf("%i max 3D channels\n", milesGlob.max3DChannels);

    AIL_set_3D_distance_factor(milesGlob.provider3D, 0.02539999969303608f);

    AIL_3D_provider_attribute(
        milesGlob.provider3D, "EAX3 room LF", &eaxRoomLowFrequency);
    if (eaxRoomLowFrequency != -1)
        mss_eaxSupported = qtrue;
    if (mss_eaxSupported)
        InitEAXManager();
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00450d70..0x00450ea8.
 * Name: exact same-module Mac symbol MSS_SetListener. The sound command record
 * supplies time, origin, and axis in that order. When EAX is active, map
 * settings are reloaded on a map-name change and the EAX listener is updated
 * before the new origin becomes the cached origin. */
void MSS_SetListener(int32_t time, const vec3_t origin, const axis_t axis)
{
    if (milesGlob.digitalDriver == NULL)
        return;

    if (mss_eaxSupported) {
        const char *const mapName = Cvar_VariableString("mapname");
        if (strcmp(mss_eaxMapName, mapName) != 0) {
            EALFileInit(mapName);
            strcpy(mss_eaxMapName, mapName);
        }

        if (origin[0] != milesGlob.listenerOrigin[0] ||
            origin[1] != milesGlob.listenerOrigin[1] ||
            origin[2] != milesGlob.listenerOrigin[2]) {
            UpdateEAXListener(origin);
        }
    }

    AxisCopy(axis, milesGlob.listenerAxis);
    VectorCopy(origin, milesGlob.listenerOrigin);
    milesGlob.listenerTime = time;
}

/* Source: CoDUOMP.exe 0x00450eb0..0x00450f37.
 * Name: exact same-module Mac symbol MSS_GetListener. Each output is optional,
 * and no cached state is exposed until the 2D digital driver exists. */
void MSS_GetListener(axis_t axis, vec3_t origin, int32_t *time)
{
    if (milesGlob.digitalDriver == NULL)
        return;
    if (axis)
        AxisCopy(milesGlob.listenerAxis, axis);
    if (origin)
        VectorCopy(milesGlob.listenerOrigin, origin);
    if (time != NULL)
        *time = milesGlob.listenerTime;
}

/* Source: CoDUOMP.exe 0x00450f40..0x00450fd1.
 * Name: exact same-module Mac symbol MSS_InitChannels. Miles sample handles
 * are native opaque pointers; only the original i386 arrays occupy four bytes
 * per slot. Provider initialization has already capped the 3D count at the
 * proven 32-slot capacity. */
void MSS_InitChannels(void)
{
    int32_t channel;

    for (channel = 0; channel < milesGlob.channelCount2D; ++channel) {
        milesGlob.sampleHandles2D[channel] =
            AIL_allocate_sample_handle(milesGlob.digitalDriver);
        if (milesGlob.sampleHandles2D[channel] == NULL) {
            Com_Error(ERR_DROP,
                      "\x15MILES 2D sound sample allocation failed on channel %i\n",
                      channel + 1);
        }
    }

    for (channel = 0; channel < milesGlob.max3DChannels; ++channel) {
        milesGlob.sampleHandles3D[channel] =
            AIL_allocate_3D_sample_handle(milesGlob.provider3D);
        if (milesGlob.sampleHandles3D[channel] == NULL) {
            Com_Error(ERR_DROP,
                      "\x15MILES 3D sound sample allocation failed on channel %i\n",
                      channel + 1);
        }
    }

    milesGlob.ambientBackgroundIndex = MSS_AMBIENT_BACKGROUND_INITIAL_INDEX;
}

/* Source: CoDUOMP.exe 0x00450fe0..0x00451024.
 * Name: exact same-module Mac symbol MSS_Attenuate. This is the original
 * linear distance rolloff, including its comparison behavior for NaNs and a
 * degenerate minimum/maximum interval. The result stays live in ST0; MSVC
 * stores no binary32 intermediate. */
float MSS_Attenuate(float distance, float minimumDistance,
                    float maximumDistance)
{
    float attenuation;

    attenuation = distance - minimumDistance;
    if (attenuation <= 0.0f)
        return 1.0f;

    attenuation /= maximumDistance - minimumDistance;
    if (attenuation >= 1.0f)
        return 0.0f;
    return 1.0f - attenuation;
}

/* Source: CoDUOMP.exe 0x00451030..0x004510cb.
 * Name: exact same-module Mac symbol MSS_GetCurrent3DPosition. Cgame VM
 * command 14 supplies the effect frame; the offset is applied with three
 * in-place VectorMA steps on the origin. */
void MSS_GetCurrent3DPosition(int32_t effectId, const vec3_t localOffset, vec3_t worldPosition)
{
    vec3_t origin;
    axis_t axis;

    VM_Call(cgvm, CGVM_GET_EFFECT_ORIGIN_AXIS, effectId, origin, axis);
    origin[0] = origin[0] + axis[0][0] * localOffset[0];
    origin[1] = origin[1] + axis[0][1] * localOffset[0];
    origin[2] = origin[2] + axis[0][2] * localOffset[0];
    origin[0] = origin[0] + axis[1][0] * localOffset[1];
    origin[1] = origin[1] + axis[1][1] * localOffset[1];
    origin[2] = origin[2] + axis[1][2] * localOffset[1];
    origin[0] = origin[0] + axis[2][0] * localOffset[2];
    origin[1] = origin[1] + axis[2][1] * localOffset[2];
    origin[2] = origin[2] + axis[2][2] * localOffset[2];
    VectorCopy(origin, worldPosition);
}

/* Source: CoDUOMP.exe 0x004510d0..0x0045117c.
 * Name: exact same-module Mac symbol MSS_Set3DPosition. Miles uses a different
 * axis convention: negative listener-right, listener-up, listener-forward.
 * Each dot product is rounded to float before crossing the Miles boundary. */
void MSS_Set3DPosition(H3DSAMPLE sample,
                       const vec3_t worldPosition)
{
    float deltaX = worldPosition[0] - milesGlob.listenerOrigin[0];
    float deltaY = worldPosition[1] - milesGlob.listenerOrigin[1];
    float deltaZ = worldPosition[2] - milesGlob.listenerOrigin[2];
    float listenerCoordinates[3];

    listenerCoordinates[0] = milesGlob.listenerAxis[0][2] * deltaZ + milesGlob.listenerAxis[0][1] * deltaY + milesGlob.listenerAxis[0][0] * deltaX;
    listenerCoordinates[1] = milesGlob.listenerAxis[1][2] * deltaZ + milesGlob.listenerAxis[1][1] * deltaY + milesGlob.listenerAxis[1][0] * deltaX;
    listenerCoordinates[2] = milesGlob.listenerAxis[2][2] * deltaZ + milesGlob.listenerAxis[2][1] * deltaY + milesGlob.listenerAxis[2][0] * deltaX;

    AIL_set_3D_position(sample,
                        -listenerCoordinates[1],
                        listenerCoordinates[2],
                        listenerCoordinates[0]);
    UpdateEAXBuffer(sample, worldPosition);
}

/* Source: CoDUOMP.exe 0x00451180..0x00451197.
 * Name: exact same-module Mac symbol MSS_IsAliasChannel3D. Menu and the
 * local/music/announcer/shellshock group are nonspatial; auto plus the normal
 * weapon/voice/item/body channels use 3D positioning. */
qboolean MSS_IsAliasChannel3D(sndAliasChannel_t aliasChannel)
{
    switch (aliasChannel) {
    case SND_ALIAS_CHANNEL_MENU:
    case SND_ALIAS_CHANNEL_LOCAL:
    case SND_ALIAS_CHANNEL_MUSIC:
    case SND_ALIAS_CHANNEL_ANNOUNCER:
    case SND_ALIAS_CHANNEL_SHELLSHOCK:
        return qfalse;
    default:
        return qtrue;
    }
}

/* Source: CoDUOMP.exe 0x004511a0..0x00451322.
 * Name and source parameter order: same-module Mac symbol MSS_SetChannelInfo
 * and its three named PPC callers. A spatial sound attached to an effect keeps
 * its position in that effect's local frame; the current frame is supplied by
 * cgame VM command 14. Retail copies the position to a local, keeps the X
 * delta in memory and Y and Z live; each dot product accumulates Z, Y, then X
 * (0x004511f5..0x00451275). Channel fields are written through the index,
 * which LTCG keeps on the stack (0x00451209, 0x00451283).
 */
void MSS_SetChannelInfo(int32_t channelIndex, int32_t effectId,
                        snd_alias_t *alias, snd_alias_t *secondaryAlias,
                        float aliasBlend, const vec3_t position, float volume,
                        float pitch, int32_t playbackRate,
                        int32_t durationMsec, int32_t timeShift)
{
    vec3_t effectOrigin;
    vec3_t delta;
    vec3_t worldPosition;
    axis_t effectAxis;

    if (effectId >= 0 && effectId < MSS_EFFECT_ID_LIMIT &&
        MSS_IsAliasChannel3D(alias->channel)) {
        VM_Call(cgvm, CGVM_GET_EFFECT_ORIGIN_AXIS, effectId, effectOrigin, effectAxis);
        VectorCopy(position, worldPosition);
        VectorSubtract(worldPosition, effectOrigin, delta);
        milesGlob.channelInfo[channelIndex].effectOffset[0] = DotProduct(delta, effectAxis[0]);
        milesGlob.channelInfo[channelIndex].effectOffset[1] = DotProduct(delta, effectAxis[1]);
        milesGlob.channelInfo[channelIndex].effectOffset[2] = DotProduct(delta, effectAxis[2]);
    } else {
        VectorClear(milesGlob.channelInfo[channelIndex].effectOffset);
    }

    milesGlob.channelInfo[channelIndex].effectId = effectId;
    milesGlob.channelInfo[channelIndex].aliasChannel = alias->channel;
    milesGlob.channelInfo[channelIndex].logicalVolume = volume;
    milesGlob.channelInfo[channelIndex].aliasPitchScale = pitch;
    milesGlob.channelInfo[channelIndex].basePlaybackRate = playbackRate;
    milesGlob.channelInfo[channelIndex].alias = alias;
    milesGlob.channelInfo[channelIndex].secondaryAlias = secondaryAlias;
    milesGlob.channelInfo[channelIndex].aliasBlend = aliasBlend;
    milesGlob.channelInfo[channelIndex].lastUpdateTime = milesGlob.lastSoundTime;
    milesGlob.channelInfo[channelIndex].endTime = milesGlob.soundTime - timeShift + durationMsec;
    milesGlob.channelInfo[channelIndex].paused = milesGlob.paused && alias->channel != SND_ALIAS_CHANNEL_MENU;
}

/* Source: CoDUOMP.exe 0x00451330..0x00451376.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_CompareReplacableChannels. Channels attached to the preferred effect
 * sort first; remaining channels sort by alias-channel priority and then by
 * end time. Explicit unsigned subtraction preserves the original wrapping
 * 32-bit comparator result without signed-overflow undefined behavior. */
int32_t MSS_CompareReplacableChannels(int32_t firstChannelIndex,
                                      int32_t secondChannelIndex,
                                      int32_t preferredEffectId)
{
    int32_t channelDifference;

    if (milesGlob.channelInfo[firstChannelIndex].effectId != milesGlob.channelInfo[secondChannelIndex].effectId) {
        if (milesGlob.channelInfo[firstChannelIndex].effectId == preferredEffectId)
            return -1;
        if (milesGlob.channelInfo[secondChannelIndex].effectId == preferredEffectId)
            return 1;
    }

    channelDifference = milesGlob.channelInfo[firstChannelIndex].aliasChannel - milesGlob.channelInfo[secondChannelIndex].aliasChannel;
    if (channelDifference)
        return channelDifference;
    /* The separate zero result survives only where the body is inlined:
     * MSS_FindReplacableChannel keeps its extra JE (0x00451510). */
    channelDifference = milesGlob.channelInfo[firstChannelIndex].endTime - milesGlob.channelInfo[secondChannelIndex].endTime;
    if (channelDifference)
        return channelDifference;
    return 0;
}

/* Source: CoDUOMP.exe 0x00451380..0x00451396.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_IsChannelReplacable. Alias channels with a numerically greater priority
 * value are protected from a request at a lower maximum channel value. */
qboolean MSS_IsChannelReplacable(int32_t channelIndex,
                                 sndAliasChannel_t maximumAliasChannel)
{
    return milesGlob.channelInfo[channelIndex].aliasChannel <= maximumAliasChannel;
}

/* Source: CoDUOMP.exe 0x004513a0..0x004514aa.
 * Name and parameter order: exact same-module Mac symbol MSS_SpatializeStream.
 * Stream positions occupy a separate 13-entry state array, while alias and
 * blend metadata use logical channel records 32..44. The normalized listener-
 * right projection maps to Miles pan as `(1 - projection) * 0.5`; distance
 * attenuation uses the alias-blended minimum and maximum ranges. */
void MSS_SpatializeStream(int32_t streamIndex, float *volume, float *pan)
{
    vec3_t direction;
    float distance;
    float rightProjection;
    snd_alias_t *alias;
    snd_alias_t *secondaryAlias;
    float aliasBlend;
    float oneMinusBlend;
    float minimumDistance;
    float attenuation;

    direction[0] = milesGlob.streamChannels[streamIndex].position[0] - milesGlob.listenerOrigin[0];
    direction[1] = milesGlob.streamChannels[streamIndex].position[1] - milesGlob.listenerOrigin[1];
    direction[2] = milesGlob.streamChannels[streamIndex].position[2] - milesGlob.listenerOrigin[2];
    distance = VectorNormalize(direction);
    rightProjection = DotProduct(direction, milesGlob.listenerAxis[1]);

    alias = milesGlob.channelInfo[MSS_STREAM_CHANNEL_FIRST + streamIndex].alias;
    secondaryAlias = milesGlob.channelInfo[MSS_STREAM_CHANNEL_FIRST + streamIndex].secondaryAlias;
    aliasBlend = milesGlob.channelInfo[MSS_STREAM_CHANNEL_FIRST + streamIndex].aliasBlend;
    oneMinusBlend = 1.0f - aliasBlend;
    minimumDistance = oneMinusBlend * alias->distanceMin + aliasBlend * secondaryAlias->distanceMin;
    if (distance - minimumDistance <= 0.0f) {
        attenuation = 1.0f;
    } else {
        attenuation = (distance - minimumDistance) /
            (oneMinusBlend * alias->distanceMax + aliasBlend * secondaryAlias->distanceMax - minimumDistance);
        if (attenuation >= 1.0f)
            attenuation = 0.0f;
        else
            attenuation = 1.0f - attenuation;
    }

    *volume *= attenuation;
    *pan = (1.0f - rightProjection) * 0.5f;
}

/* Source: CoDUOMP.exe 0x004514b0..0x0045152b.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_FindReplacableChannel (r3 effect, r4 alias channel, r5 first, r6 count).
 * The Windows build passes the first index and count in ECX/EDX and the
 * remaining values on the stack. It rejects records above the caller's maximum alias-channel
 * priority, then prefers the requested effect, the lower alias-channel value,
 * and finally the earlier end time. The original spelling is retained. */
int32_t MSS_FindReplacableChannel(int32_t preferredEffectId,
                                  sndAliasChannel_t maximumAliasChannel,
                                  int32_t firstChannelIndex,
                                  int32_t channelCount)
{
    int32_t bestChannelIndex = -1;
    int32_t channelIndex;

    for (channelIndex = firstChannelIndex;
         channelIndex < firstChannelIndex + channelCount; ++channelIndex) {
        if (!MSS_IsChannelReplacable(channelIndex, maximumAliasChannel))
            continue;
        if (bestChannelIndex < 0 ||
            MSS_CompareReplacableChannels(channelIndex, bestChannelIndex,
                                           preferredEffectId) < 0) {
            bestChannelIndex = channelIndex;
        }
    }
    return bestChannelIndex;
}

/* Source: CoDUOMP.exe 0x00451530..0x0045154f.
 * Name: exact same-module Mac symbol MSS_Stop2DChannel. */
void MSS_Stop2DChannel(int32_t channelIndex)
{
    AIL_end_sample(
        milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST]);
    milesGlob.channelInfo[channelIndex].paused = qfalse;
}

/* Source: CoDUOMP.exe 0x00451550..0x0045156f.
 * Name: exact same-module Mac symbol MSS_Pause2DChannel. */
void MSS_Pause2DChannel(int32_t channelIndex)
{
    AIL_stop_sample(
        milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST]);
    milesGlob.channelInfo[channelIndex].paused = qtrue;
}

/* Source: CoDUOMP.exe 0x00451570..0x00451597.
 * Name: exact same-module Mac symbol MSS_Unpause2DChannel. The elapsed pause
 * duration is added to the channel's scheduled end time before it becomes
 * eligible for replacement again. */
void MSS_Unpause2DChannel(int32_t channelIndex, int32_t timeShift)
{
    AIL_resume_sample(
        milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST]);
    milesGlob.channelInfo[channelIndex].endTime += timeShift;
    milesGlob.channelInfo[channelIndex].paused = qfalse;
}

/* Source: CoDUOMP.exe 0x004515a0..0x004515c8.
 * Name: exact same-module Mac symbol MSS_Is2DChannelFree. A paused sample is
 * deliberately retained even when Miles reports a completed sample. */
qboolean MSS_Is2DChannelFree(int32_t channelIndex)
{
    if (milesGlob.channelInfo[channelIndex].paused)
        return qfalse;
    return AIL_sample_status(
               milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST]) ==
           AUDIO_SAMPLE_STATUS_DONE;
}

/* Source: CoDUOMP.exe 0x004515d0..0x00451664.
 * Name: exact same-module Mac symbol MSS_FindFree2DChannel. It first reuses a
 * completed, unpaused sample. When all active slots are occupied it applies
 * the shared replacement policy and explicitly ends the selected sample. */
int32_t MSS_FindFree2DChannel(int32_t preferredEffectId,
                              sndAliasChannel_t maximumAliasChannel)
{
    int32_t sampleIndex;
    int32_t replacedChannelIndex;

    for (sampleIndex = 0; sampleIndex < milesGlob.channelCount2D;
         ++sampleIndex) {
        if (MSS_Is2DChannelFree(sampleIndex + MSS_2D_CHANNEL_FIRST))
            return sampleIndex + MSS_2D_CHANNEL_FIRST;
    }

    replacedChannelIndex = MSS_FindReplacableChannel(
        preferredEffectId, maximumAliasChannel, MSS_2D_CHANNEL_FIRST,
        milesGlob.channelCount2D);
    if (replacedChannelIndex > 0)
        MSS_Stop2DChannel(replacedChannelIndex);
    return replacedChannelIndex;
}

/* Source: CoDUOMP.exe 0x00451670..0x0045168f.
 * Name: exact same-module Mac symbol MSS_Stop3DChannel. */
void MSS_Stop3DChannel(int32_t channelIndex)
{
    AIL_end_3D_sample(milesGlob.sampleHandles3D[channelIndex]);
    milesGlob.channelInfo[channelIndex].paused = qfalse;
}

/* Source: CoDUOMP.exe 0x00451690..0x004516af.
 * Name: exact same-module Mac symbol MSS_Pause3DChannel. */
void MSS_Pause3DChannel(int32_t channelIndex)
{
    AIL_stop_3D_sample(milesGlob.sampleHandles3D[channelIndex]);
    milesGlob.channelInfo[channelIndex].paused = qtrue;
}

/* Source: CoDUOMP.exe 0x004516b0..0x004516d7.
 * Name: exact same-module Mac symbol MSS_Unpause3DChannel. */
void MSS_Unpause3DChannel(int32_t channelIndex, int32_t timeShift)
{
    AIL_resume_3D_sample(milesGlob.sampleHandles3D[channelIndex]);
    milesGlob.channelInfo[channelIndex].endTime += timeShift;
    milesGlob.channelInfo[channelIndex].paused = qfalse;
}

/* Source: CoDUOMP.exe 0x004516e0..0x00451708.
 * Name: exact same-module Mac symbol MSS_Is3DChannelFree. */
qboolean MSS_Is3DChannelFree(int32_t channelIndex)
{
    if (milesGlob.channelInfo[channelIndex].paused)
        return qfalse;
    return AIL_3D_sample_status(milesGlob.sampleHandles3D[channelIndex]) ==
           AUDIO_SAMPLE_STATUS_DONE;
}

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
int32_t MSS_FindFree3DChannel(int32_t preferredEffectId,
                              sndAliasChannel_t maximumAliasChannel)
{
    int32_t channelIndex;
    int32_t replacedChannelIndex;

    for (channelIndex = MSS_3D_CHANNEL_FIRST;
         channelIndex < milesGlob.max3DChannels;
         ++channelIndex) {
        if (MSS_Is3DChannelFree(channelIndex))
            return channelIndex;
    }

    replacedChannelIndex = MSS_FindReplacableChannel(
        preferredEffectId, maximumAliasChannel, MSS_3D_CHANNEL_FIRST,
        milesGlob.max3DChannels);
    if (replacedChannelIndex > MSS_3D_CHANNEL_FIRST)
        MSS_Stop3DChannel(replacedChannelIndex);
    return replacedChannelIndex;
}

/* Source: CoDUOMP.exe 0x004517a0..0x004517c4.
 * Name: exact same-module Mac symbol MSS_StopStreamChannel. Stream channels
 * use logical IDs 32..44; the native handle array uses local indices 0..12. */
void MSS_StopStreamChannel(int32_t channelIndex)
{
    AIL_close_stream(milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST]);
    milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST] = NULL;
    milesGlob.channelInfo[channelIndex].paused = qfalse;
}

/* Source: CoDUOMP.exe 0x004517d0..0x004517f1.
 * Name: exact same-module Mac symbol MSS_PauseStreamChannel. */
void MSS_PauseStreamChannel(int32_t channelIndex)
{
    AIL_pause_stream(
        milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST], qtrue);
    milesGlob.channelInfo[channelIndex].paused = qtrue;
}

/* Source: CoDUOMP.exe 0x00451800..0x00451829.
 * Name: exact same-module Mac symbol MSS_UnpauseStreamChannel. */
void MSS_UnpauseStreamChannel(int32_t channelIndex, int32_t timeShift)
{
    AIL_pause_stream(
        milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST], qfalse);
    milesGlob.channelInfo[channelIndex].endTime += timeShift;
    milesGlob.channelInfo[channelIndex].paused = qfalse;
}

/* Source: CoDUOMP.exe 0x00451830..0x00451877.
 * Name: exact same-module Mac symbol MSS_IsStreamChannelFree. Completed
 * streams are closed here and their slots cleared before being reported free. */
qboolean MSS_IsStreamChannelFree(int32_t channelIndex)
{
    if (milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST] == NULL)
        return qtrue;
    if (!milesGlob.channelInfo[channelIndex].paused &&
        AIL_stream_status(milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST]) == AUDIO_SAMPLE_STATUS_DONE) {
        AIL_close_stream(milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST]);
        milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST] = NULL;
        return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00451880..0x00451934.
 * Name: exact same-module Mac symbol MSS_FindFreeStreamChannel. Slots 0..4
 * are reserved for dedicated streams; alias playback searches slots 5..12,
 * represented by logical channel IDs 37..44 in milesGlob.channelInfo. */
int32_t MSS_FindFreeStreamChannel(int32_t preferredEffectId,
                                  sndAliasChannel_t maximumAliasChannel)
{
    int32_t streamIndex;
    int32_t replacedChannelIndex;

    for (streamIndex = MSS_ALIAS_STREAM_SLOT_FIRST;
         streamIndex < milesGlob.streamChannelCount; ++streamIndex) {
        if (MSS_IsStreamChannelFree(MSS_STREAM_CHANNEL_FIRST + streamIndex))
            return MSS_STREAM_CHANNEL_FIRST + streamIndex;
    }

    replacedChannelIndex = MSS_FindReplacableChannel(
        preferredEffectId, maximumAliasChannel,
        MSS_ALIAS_STREAM_CHANNEL_FIRST,
        milesGlob.streamChannelCount - MSS_ALIAS_STREAM_SLOT_FIRST);
    if (replacedChannelIndex > 0)
        MSS_StopStreamChannel(replacedChannelIndex);
    return replacedChannelIndex;
}

/* Source: CoDUOMP.exe 0x00451940..0x00451aa7.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_StopEntityChannel. Every channel family uses the same effect/alias
 * identity pair. The free tests preserve completed samples and reclaim
 * completed streams; active or paused matches are stopped explicitly. */
void MSS_StopEntityChannel(int32_t effectId,
                           sndAliasChannel_t aliasChannel)
{
    int32_t channelIndex;

    for (channelIndex = MSS_3D_CHANNEL_FIRST;
         channelIndex < milesGlob.max3DChannels;
         ++channelIndex) {
        const mss_channel_info_t *const channel =
            &milesGlob.channelInfo[channelIndex];
        if (channel->effectId == effectId &&
            channel->aliasChannel == aliasChannel &&
            !MSS_Is3DChannelFree(channelIndex)) {
            MSS_Stop3DChannel(channelIndex);
        }
    }
    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        const mss_channel_info_t *const channel =
            &milesGlob.channelInfo[channelIndex];
        if (channel->effectId == effectId &&
            channel->aliasChannel == aliasChannel &&
            !MSS_IsStreamChannelFree(channelIndex)) {
            MSS_StopStreamChannel(channelIndex);
        }
    }
    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        const mss_channel_info_t *const channel =
            &milesGlob.channelInfo[channelIndex];
        if (channel->effectId == effectId &&
            channel->aliasChannel == aliasChannel &&
            !MSS_Is2DChannelFree(channelIndex)) {
            MSS_Stop2DChannel(channelIndex);
        }
    }
}

/* Source: CoDUOMP.exe 0x00451ab0..0x00451adf.
 * Name and parameter roles: exact same-module Mac symbol MSS_SampleType and
 * the Windows audio_set_sample_type caller. The return values are the Miles
 * mono/stereo, 8/16-bit, and IMA ADPCM format constants. */
audio_sample_type_t MSS_SampleType(int32_t waveFormatTag,
                                 int32_t sampleBits,
                                 int32_t channelCount)
{
    if (channelCount == AUDIO_CHANNEL_COUNT_MONO) {
        if (waveFormatTag == AUDIO_WAVE_FORMAT_IMA_ADPCM)
            return AUDIO_SAMPLE_TYPE_MONO_IMA_ADPCM;
        return sampleBits > AUDIO_SAMPLE_BITS_8
                   ? AUDIO_SAMPLE_TYPE_MONO_16
                   : AUDIO_SAMPLE_TYPE_MONO_8;
    }

    if (waveFormatTag == AUDIO_WAVE_FORMAT_IMA_ADPCM)
        return AUDIO_SAMPLE_TYPE_STEREO_IMA_ADPCM;
    return sampleBits > AUDIO_SAMPLE_BITS_8
               ? AUDIO_SAMPLE_TYPE_STEREO_16
               : AUDIO_SAMPLE_TYPE_STEREO_8;
}

/* Source: CoDUOMP.exe 0x00451ae0..0x00451ce2.
 * Name: exact same-module Mac symbol MSS_StartAlias2DSample. The alias
 * precedes the result pointer: that order gives retail's alias-ECX/out-EAX
 * register arguments (0x00451ae7, caller 0x004520bb). Loaded sound metadata is
 * passed directly to the Miles sample API. Playback-rate and fractional-start
 * conversions use FastRound, matching the executable's float store, exact
 * 2^-30 bias, and x87 FISTP. Returns the non-looping duration in milliseconds,
 * or zero for a loop or allocation failure. */
int32_t MSS_StartAlias2DSample(snd_alias_t *alias,
                                int32_t *outChannelIndex,
                                snd_alias_t *secondaryAlias,
                                float aliasBlend, int32_t effectId,
                                float volume, float pitch,
                                int32_t timeShift, float startFraction)
{
    const int32_t channelIndex =
        MSS_FindFree2DChannel(effectId, alias->channel);
    HSAMPLE sample;
    const snd_alias_sound_file_t *soundFile;
    float scaledPlaybackRate;
    int32_t playbackRate;
    float sampleVolume;
    int32_t durationMsec;
    int32_t samplePositionMsec;
    if (outChannelIndex != NULL)
        *outChannelIndex = channelIndex;
    if (channelIndex < 0)
        return 0;

    sample = milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST];
    soundFile = alias->soundFileInfo;

    AIL_init_sample(sample);
    AIL_set_sample_type(
        sample,
        MSS_SampleType(soundFile->formatTag, soundFile->bitsPerSample,
                       soundFile->channelCount),
        0);
    AIL_set_sample_address(sample, soundFile->data, soundFile->dataLength);
    AIL_set_sample_adpcm_block_size(sample, soundFile->blockSize);

    scaledPlaybackRate = (float)(
        soundFile->sampleRate *
        milesGlob.playbackRateScale * pitch);
    playbackRate = FastRound(scaledPlaybackRate);
    AIL_set_sample_playback_rate(sample, playbackRate);

    sampleVolume = (float)(
        milesGlob.effectVolume *
        milesGlob.channelVolumes[alias->channel].current *
        volume);
    AIL_set_sample_volume_pan(sample, sampleVolume, 0.5f);
    AIL_set_sample_loop_count(sample, alias->loop == 0);
    AIL_set_sample_reverb_levels(sample, 1.0f, milesGlob.environment.reverbLevel);

    AIL_sample_ms_position(sample, &durationMsec, NULL);

    if (startFraction != 0.0f) {
        const float scaledPosition =
            (float)(durationMsec *
                    startFraction);
        samplePositionMsec = FastRound(scaledPosition);
    } else {
        samplePositionMsec = timeShift;
    }

    /* Retail repeats the pause test in each position branch (0x00451c69, 0x00451c81). */
    if (samplePositionMsec != 0) {
        AIL_set_sample_ms_position(sample, samplePositionMsec);
        if (!milesGlob.paused || alias->channel == SND_ALIAS_CHANNEL_MENU)
            AIL_resume_sample(sample);
    } else if (!milesGlob.paused || alias->channel == SND_ALIAS_CHANNEL_MENU) {
        AIL_start_sample(sample);
    }

    if (alias->loop != 0)
        durationMsec = 0;
    MSS_SetChannelInfo(channelIndex, effectId, alias, secondaryAlias,
                       aliasBlend, NULL, volume, pitch,
                       (int32_t)soundFile->sampleRate,
                       durationMsec, samplePositionMsec);
    return durationMsec;
}

#pragma optimize("p", on)
int32_t MSS_StartAlias3DSample(snd_alias_t *alias,
                                const vec3_t position,
                                int32_t *outChannelIndex,
                                snd_alias_t *secondaryAlias,
                                float aliasBlend, int32_t effectId,
                                float volume, float pitch,
                                int32_t timeShift, float startFraction)
{
    const int32_t channelIndex =
        MSS_FindFree3DChannel(effectId, alias->channel);
    H3DSAMPLE sample;
    const snd_alias_sound_file_t *soundFile;
    float oneMinusBlend;
    float minimumDistance;
    float maximumDistance;
    vec3_t listenerDelta;
    int32_t component;
    float distance;
    float attenuatedVolume;
    int32_t basePlaybackRate;
    float scaledPlaybackRate;
    int32_t playbackRate;
    float scaledDuration;
    int32_t durationMsec;
    int32_t samplePositionMsec;
    if (outChannelIndex != NULL)
        *outChannelIndex = channelIndex;
    if (channelIndex < 0)
        return 0;

    sample = milesGlob.sampleHandles3D[channelIndex];
    soundFile = alias->soundFileInfo;
    oneMinusBlend = 1.0f - aliasBlend;
    minimumDistance = (float)(
        oneMinusBlend * alias->distanceMin +
        aliasBlend *
            secondaryAlias->distanceMin);
    maximumDistance = (float)(
        oneMinusBlend * alias->distanceMax +
        aliasBlend *
            secondaryAlias->distanceMax);

    AIL_set_3D_sample_info(sample, soundFile);

    for (component = 0; component < 3; ++component) {
        listenerDelta[component] =
            milesGlob.listenerOrigin[component] - position[component];
    }
    {
        volatile float length = (float)sqrt(
            listenerDelta[0] * listenerDelta[0] +
            (listenerDelta[1] * listenerDelta[1] +
             listenerDelta[2] * listenerDelta[2]));
        distance = length;
    }

    attenuatedVolume =
        MSS_Attenuate(distance, minimumDistance, maximumDistance) *
        milesGlob.channelVolumes[alias->channel].current *
        volume;
    AIL_set_3D_sample_volume(sample, milesGlob.effectVolume * attenuatedVolume);
    AIL_set_3D_sample_distances(sample, maximumDistance, maximumDistance);

    basePlaybackRate = AIL_3D_sample_playback_rate(sample);
    scaledPlaybackRate =
        (float)basePlaybackRate * milesGlob.playbackRateScale * pitch;
    playbackRate = FastRound(scaledPlaybackRate);
    AIL_set_3D_sample_playback_rate(sample, playbackRate);
    MSS_Set3DPosition(sample, position);
    AIL_set_3D_sample_loop_count(sample, alias->loop == 0);
    /* Retail pushes the level in each arm before one shared call
     * (0x00451ec9, 0x00451ed6). */
    if (mss_eaxEnvironmentSet)
        AIL_set_3D_sample_effects_level(sample, 1.0f);
    else
        AIL_set_3D_sample_effects_level(sample, milesGlob.environment.reverbLevel);

    /* The rate is converted inside the expression, after the scale multiply
     * (0x00451f07). */
    scaledDuration = (float)(soundFile->sampleCount * 1000u) *
        milesGlob.playbackRateScale / (float)playbackRate;
    durationMsec = FastRound(scaledDuration);

    if (startFraction != 0.0f) {
        const float durationMsecFloat = (float)durationMsec;
        const float scaledPosition =
            (float)(durationMsecFloat *
                    startFraction);
        samplePositionMsec = FastRound(scaledPosition);
    } else {
        samplePositionMsec = timeShift;
    }

    if (samplePositionMsec != 0) {
            const float dataLengthFloat = (float)soundFile->dataLength;
        const float scaledByteOffset =
            (float)(dataLengthFloat *
                    startFraction);
        AIL_set_3D_sample_offset(sample, FastRound(scaledByteOffset));
        if (!milesGlob.paused)
            AIL_resume_3D_sample(sample);
    } else if (!milesGlob.paused) {
        AIL_start_3D_sample(sample);
    }

    if (alias->loop != 0)
        durationMsec = 0;
    MSS_SetChannelInfo(channelIndex, effectId, alias, secondaryAlias,
                       aliasBlend, position, volume, pitch,
                       (int32_t)soundFile->sampleRate,
                       durationMsec, samplePositionMsec);
    return durationMsec;
}
#pragma optimize("", on)

/* Source: CoDUOMP.exe 0x00452040..0x004520c9.
 * Name and parameter order: exact same-module Mac symbol MSS_StartAliasSample
 * (channel-index out-parameter last, as in MSS_StartAliasStream). The order
 * sets the pre-coloured argument interference in MSS_PlaySoundAlias_Internal,
 * which is what gives retail its secondaryAlias-in-EBP colouring there.
 * The loaded-file failure diagnostic deliberately names the sound file before
 * its alias. Menu and non-spatial channels use a 2D sample; the other alias
 * channels use the supplied world position and a 3D sample. The selected
 * starter's duration is forwarded unchanged; an unloaded file returns zero. */
int32_t MSS_StartAliasSample(snd_alias_t *alias, snd_alias_t *secondaryAlias, float aliasBlend, int32_t effectId, const vec3_t position, float volume, float pitch, int32_t timeShift, int32_t *outChannelIndex)
{
    if (alias->soundFileInfo == NULL) {
        Com_DPrintf(
            "Tried to play sound '%s' from alias '%s', but it was not "
            "successfully loaded.\n",
            alias->soundFile, alias->aliasName);
        if (outChannelIndex != NULL)
            *outChannelIndex = -1;
        return 0;
    }

    if (MSS_IsAliasChannel3D(alias->channel)) {
        return MSS_StartAlias3DSample(
            alias, position, outChannelIndex, secondaryAlias, aliasBlend,
            effectId, volume, pitch, timeShift, 0.0f);
    }

    return MSS_StartAlias2DSample(
        alias, outChannelIndex, secondaryAlias, aliasBlend, effectId,
        volume, pitch, timeShift, 0.0f);
}

/* Source: CoDUOMP.exe 0x004520d0..0x0045236a.
 * Name and source parameter order: exact same-module Mac symbol
 * MSS_StartAliasStreamOnChannel and its Windows callers. Logical stream
 * channels 32..44 map onto the thirteen Miles stream handles. With mss_q3fs
 * enabled, Miles uses the engine file callbacks and receives the qpath;
 * otherwise it receives the filesystem-resolved native path. The returned
 * value is the total non-looping duration, or zero on failure/looping. */
int32_t MSS_StartAliasStreamOnChannel(
    snd_alias_t *alias, snd_alias_t *secondaryAlias, float aliasBlend,
    int32_t effectId, const vec3_t position, float volume, float pitch,
    int32_t timeShift, float startFraction, int32_t channelIndex)
{
    const char *qpath;
    HSTREAM stream;
    int32_t basePlaybackRate;
    int32_t durationMsec;
    int32_t streamPositionMsec;
    float pan;

    if (!alias->streamedFileExists) {
        Com_DPrintf(
            "Tried to play streamed sound '%s' from alias '%s', but it was "
            "not found at load time.\n",
            alias->soundFile, alias->aliasName);
        return 0;
    }

    if (milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST] != NULL) {
        AIL_close_stream(milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST]);
        milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST] = NULL;
    }

    qpath = va("sound/%s", alias->soundFile);
    if (mss_q3fs->integer) {
        stream = AIL_open_stream(milesGlob.digitalDriver, qpath, 0);
    } else {
        const char *osPath = FS_ShortOSFilePath(qpath);
        stream = AIL_open_stream(milesGlob.digitalDriver, osPath, 0);
    }
    if (stream == NULL) {
        Com_Printf("Couldn't play stream '%s' from alias '%s' - %s\n",
                   qpath, alias->aliasName, AIL_last_error());
        return 0;
    }
    milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST] = stream;

    basePlaybackRate = AIL_stream_playback_rate(stream);
    AIL_set_stream_playback_rate(stream, FastRound(basePlaybackRate * milesGlob.playbackRateScale * pitch));
    AIL_set_stream_volume_pan(stream, milesGlob.effectVolume * milesGlob.channelVolumes[alias->channel].current * volume, 0.5f);
    AIL_set_stream_loop_count(stream, alias->loop == 0);
    AIL_set_stream_reverb_levels(stream, 1.0f, milesGlob.environment.reverbLevel);

    AIL_stream_ms_position(stream, &durationMsec, NULL);

    if (startFraction != 0.0f)
        streamPositionMsec = FastRound(durationMsec * startFraction);
    else
        streamPositionMsec = timeShift;

    if (streamPositionMsec != 0) {
        AIL_set_stream_ms_position(stream, streamPositionMsec);
        if (!milesGlob.paused || alias->channel == SND_ALIAS_CHANNEL_MENU)
            AIL_pause_stream(stream, qfalse);
    } else if (!milesGlob.paused || alias->channel == SND_ALIAS_CHANNEL_MENU) {
        AIL_start_stream(stream);
    }

    if (alias->loop)
        durationMsec = 0;

    milesGlob.streamChannels[channelIndex - MSS_STREAM_CHANNEL_FIRST].is3D = MSS_IsAliasChannel3D(alias->channel);
    VectorCopy(position, milesGlob.streamChannels[channelIndex - MSS_STREAM_CHANNEL_FIRST].position);

    MSS_SetChannelInfo(channelIndex, effectId, alias, secondaryAlias,
                       aliasBlend, position, volume, pitch,
                       basePlaybackRate, durationMsec,
                       streamPositionMsec);

    if (milesGlob.streamChannels[channelIndex - MSS_STREAM_CHANNEL_FIRST].is3D) {
        MSS_SpatializeStream(channelIndex - MSS_STREAM_CHANNEL_FIRST, &volume, &pan);
        AIL_set_stream_volume_pan(stream, milesGlob.effectVolume * volume, pan);
    }

    return durationMsec;
}

/* Source: CoDUOMP.exe 0x00452370..0x004523b9.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_StartAliasStream. Alias streams use the replaceable stream-slot range;
 * the optional result receives the logical channel even when allocation
 * fails, matching the loaded-sample starters. */
int32_t MSS_StartAliasStream(snd_alias_t *alias, snd_alias_t *secondaryAlias, float aliasBlend, int32_t effectId, const vec3_t position, float volume, float pitch, int32_t timeShift, float startFraction, int32_t *outChannelIndex)
{
    const int32_t channelIndex =
        MSS_FindFreeStreamChannel(effectId, alias->channel);
    if (outChannelIndex != NULL)
        *outChannelIndex = channelIndex;
    if (channelIndex < 0)
        return 0;

    return MSS_StartAliasStreamOnChannel(
        alias, secondaryAlias, aliasBlend, effectId, position, volume,
        pitch, timeShift, startFraction, channelIndex);
}

/* Source: CoDUOMP.exe 0x004523c0..0x004527ba.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_ContinueLoopingSound and its Windows caller. The Mac call graph also
 * proves the three family-specific free-channel helpers that MSVC inlined in
 * this body. Alias names are compared by pointer exactly as in the executable;
 * the alias table interns these strings. */
qboolean MSS_ContinueLoopingSound(
    snd_alias_t *alias, snd_alias_t *secondaryAlias, float aliasBlend,
    float pitchScale, int32_t effectId, const vec3_t position,
    int32_t *outChannelIndex)
{
    int32_t channelIndex;

    if (pitchScale == 0.0f)
        pitchScale = 1.0f;

    for (channelIndex = MSS_3D_CHANNEL_FIRST;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        float scaledPlaybackRate;
        if (milesGlob.channelInfo[channelIndex].effectId != effectId ||
            MSS_Is3DChannelFree(channelIndex) ||
            milesGlob.channelInfo[channelIndex].alias->loop == 0 ||
            milesGlob.channelInfo[channelIndex].alias->aliasName != alias->aliasName ||
            milesGlob.channelInfo[channelIndex].secondaryAlias->aliasName !=
                secondaryAlias->aliasName) {
            continue;
        }

        /* Mac 0x332fc/0x33304 (and the 2D/stream arms) store the blended
         * volume, then scale it in place; retail keeps one x87 product and
         * one store (0x00452488), and the pitch test then loads pitchMin
         * into ESI (0x0045248e). */
        milesGlob.channelInfo[channelIndex].logicalVolume =
            (1.0f - aliasBlend) * alias->volumeMin + aliasBlend * secondaryAlias->volumeMin;
        milesGlob.channelInfo[channelIndex].logicalVolume *= MSS_ALIAS_VOLUME_SCALE;
        /* Retail compares max against min and sums the secondary term
         * first (0x0045249a..0x004524c6). */
        if ((alias->pitchMin != 1.0f ||
             secondaryAlias->pitchMin != 1.0f) &&
            alias->pitchMax == alias->pitchMin &&
            secondaryAlias->pitchMax == secondaryAlias->pitchMin) {
            milesGlob.channelInfo[channelIndex].aliasPitchScale = (float)(
                aliasBlend *
                    secondaryAlias->pitchMin +
                (1.0f - aliasBlend) *
                    alias->pitchMin);
        }

        scaledPlaybackRate = (float)(
            milesGlob.channelInfo[channelIndex].basePlaybackRate *
            milesGlob.channelInfo[channelIndex].aliasPitchScale *
            milesGlob.playbackRateScale *
            pitchScale);
        AIL_set_3D_sample_playback_rate(
            milesGlob.sampleHandles3D[channelIndex],
            FastRound(scaledPlaybackRate));
        MSS_Set3DPosition(milesGlob.sampleHandles3D[channelIndex], position);
        milesGlob.channelInfo[channelIndex].lastUpdateTime = milesGlob.lastSoundTime;
        milesGlob.channelInfo[channelIndex].aliasBlend = aliasBlend;
        if (outChannelIndex != NULL)
            *outChannelIndex = channelIndex;
        return qtrue;
    }
    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        float oneMinusBlend;
        float scaledPlaybackRate;
        if (milesGlob.channelInfo[channelIndex].effectId != effectId ||
            MSS_Is2DChannelFree(channelIndex) ||
            milesGlob.channelInfo[channelIndex].alias->loop == 0 ||
            milesGlob.channelInfo[channelIndex].alias->aliasName != alias->aliasName ||
            milesGlob.channelInfo[channelIndex].secondaryAlias->aliasName !=
                secondaryAlias->aliasName) {
            continue;
        }

        oneMinusBlend = (float)(1.0f - aliasBlend);
        milesGlob.channelInfo[channelIndex].logicalVolume =
            oneMinusBlend * alias->volumeMin + aliasBlend * secondaryAlias->volumeMin;
        milesGlob.channelInfo[channelIndex].logicalVolume *= MSS_ALIAS_VOLUME_SCALE;

        scaledPlaybackRate = (float)(
            milesGlob.channelInfo[channelIndex].basePlaybackRate *
            milesGlob.channelInfo[channelIndex].aliasPitchScale *
            milesGlob.playbackRateScale *
            pitchScale);
        AIL_set_sample_playback_rate(
            milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST],
            FastRound(scaledPlaybackRate));
        milesGlob.channelInfo[channelIndex].lastUpdateTime = milesGlob.lastSoundTime;
        milesGlob.channelInfo[channelIndex].aliasBlend = aliasBlend;
        if (outChannelIndex != NULL)
            *outChannelIndex = channelIndex;
        return qtrue;
    }
    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        float oneMinusBlend;
        float scaledPlaybackRate;
        if (milesGlob.channelInfo[channelIndex].effectId != effectId ||
            MSS_IsStreamChannelFree(channelIndex) ||
            milesGlob.channelInfo[channelIndex].alias->loop == 0 ||
            milesGlob.channelInfo[channelIndex].alias->aliasName != alias->aliasName ||
            milesGlob.channelInfo[channelIndex].secondaryAlias->aliasName !=
                secondaryAlias->aliasName) {
            continue;
        }

        oneMinusBlend = (float)(1.0f - aliasBlend);
        milesGlob.channelInfo[channelIndex].logicalVolume =
            oneMinusBlend * alias->volumeMin + aliasBlend * secondaryAlias->volumeMin;
        milesGlob.channelInfo[channelIndex].logicalVolume *= MSS_ALIAS_VOLUME_SCALE;
        scaledPlaybackRate = (float)(
            milesGlob.channelInfo[channelIndex].basePlaybackRate *
            milesGlob.channelInfo[channelIndex].aliasPitchScale *
            milesGlob.playbackRateScale *
            pitchScale);
        AIL_set_stream_playback_rate(
            milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST],
            FastRound(scaledPlaybackRate));
        /* Retail addresses the record from channelIndex << 4 (0x00452771). */
        VectorCopy(position,
                   milesGlob.streamChannels[channelIndex - MSS_STREAM_CHANNEL_FIRST].position);
        milesGlob.channelInfo[channelIndex].lastUpdateTime = milesGlob.lastSoundTime;
        milesGlob.channelInfo[channelIndex].aliasBlend = aliasBlend;
        if (outChannelIndex != NULL)
            *outChannelIndex = channelIndex;
        return qtrue;
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x004527c0..0x00452867.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_ChoosePitchAndVolume and the Windows caller. Blend interpolation is
 * rounded to float before each independent MSVC-rand selection. Volume uses
 * the original 0.8 output scale; pitch does not. */
void MSS_ChoosePitchAndVolume(snd_alias_t *alias,
                              snd_alias_t *secondaryAlias,
                              float aliasBlend, float *outVolume,
                              float *outPitch)
{
    float volumeMin;
    float volumeMax;
    float pitchMin;
    float pitchMax;

    volumeMin = (1.0f - aliasBlend) * alias->volumeMin + aliasBlend * secondaryAlias->volumeMin;
    volumeMax = (1.0f - aliasBlend) * alias->volumeMax + aliasBlend * secondaryAlias->volumeMax;
    pitchMin = (1.0f - aliasBlend) * alias->pitchMin + aliasBlend * secondaryAlias->pitchMin;
    pitchMax = (1.0f - aliasBlend) * alias->pitchMax + aliasBlend * secondaryAlias->pitchMax;

    *outVolume = (volumeMin + (float)(rand() * MSS_RANDOM_UNIT) * (volumeMax - volumeMin)) * MSS_ALIAS_VOLUME_SCALE;
    *outPitch = pitchMin + (float)(rand() * MSS_RANDOM_UNIT) * (pitchMax - pitchMin);
}

#pragma optimize("p", on)
int32_t MSS_PlaySoundAlias_Internal(
    snd_alias_t *alias, snd_alias_t *secondaryAlias, float aliasBlend,
    float pitchScale, int32_t effectId, const vec3_t position,
    int32_t *outChannelIndex, int32_t timeShift)
{
    float volume;
    float pitch;
    float maximumDistance;

    if (milesGlob.digitalDriver == NULL)
        return 0;

    if (outChannelIndex != NULL)
        *outChannelIndex = -1;

    if (MSS_IsAliasChannel3D(alias->channel)) {
        maximumDistance = (1.0f - aliasBlend) * alias->distanceMax + aliasBlend * secondaryAlias->distanceMax;
        if (VectorDistanceSquared(position, milesGlob.listenerOrigin) > maximumDistance * maximumDistance)
            return 0;
    }

    if (MSS_ContinueLoopingSound(
            alias, secondaryAlias, aliasBlend, pitchScale, effectId,
            position, outChannelIndex)) {
        return 0;
    }

    if (alias->channel != SND_ALIAS_CHANNEL_AUTO)
        MSS_StopEntityChannel(effectId, alias->channel);

    MSS_ChoosePitchAndVolume(alias, secondaryAlias, aliasBlend,
                             &volume, &pitch);
    if (pitchScale != 0.0f)
        pitch = (float)(pitch *
                        pitchScale);

    switch (alias->type) {
    case SND_ALIAS_TYPE_LOADED:
        return MSS_StartAliasSample(alias, secondaryAlias, aliasBlend, effectId, position, volume, pitch, timeShift, outChannelIndex);
    case SND_ALIAS_TYPE_STREAMED:
        return MSS_StartAliasStream(alias, secondaryAlias, aliasBlend, effectId, position, volume, pitch, timeShift, 0.0f, outChannelIndex);
    }
    return 0;
}
#pragma optimize("", on)

/* Source: CoDUOMP.exe 0x004529f0..0x00452a13.
 * Name and signature: exact same-module Mac symbol MSS_PlaySoundAlias. The
 * unblended public entry supplies the same alias as both blend endpoints and
 * does not request the allocated channel index. */
int32_t MSS_PlaySoundAlias(snd_alias_t *alias, int32_t effectId,
                           const vec3_t position, int32_t timeShift)
{
    if (alias == NULL)
        return 0;
    return MSS_PlaySoundAlias_Internal(
        alias, alias, 0.0f, 0.0f, effectId, position, NULL, timeShift);
}

/* Source: CoDUOMP.exe 0x00452a20..0x00452b99.
 * Name and signature: exact same-module Mac symbol
 * MSS_ValidateSoundAliasBlend. Alias string and sound-file identity are
 * pointer comparisons in both original builds. Looping blends additionally
 * require fixed pitch and volume on both endpoints because repeated random
 * selection would not remain synchronized. */
qboolean MSS_ValidateSoundAliasBlend(const snd_alias_t *alias,
                                     const snd_alias_t *secondaryAlias,
                                     qboolean reportError)
{
    if (alias == secondaryAlias)
        return qtrue;

    if (alias->soundFile != secondaryAlias->soundFile) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but they don't use the same sound file\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }
    if (alias->loop != secondaryAlias->loop) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but they do not have the same looping status\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }
    if (alias->type != secondaryAlias->type) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but they are not both loaded or both streamed\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }
    if (alias->channel != secondaryAlias->channel) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but they don't use the same channel\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }
    if (alias->isMaster != secondaryAlias->isMaster) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but only one of them is a 'master' alias\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }
    if (alias->isSlave != secondaryAlias->isSlave) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but only one of them is a 'slave' alias\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }

    if (alias->loop != 0 &&
        (alias->pitchMin != alias->pitchMax ||
         secondaryAlias->pitchMin != secondaryAlias->pitchMax)) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but they are looping and at least one of them has a random "
                "pitch\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }
    if (alias->loop != 0 &&
        (alias->volumeMin != alias->volumeMax ||
         secondaryAlias->volumeMin != secondaryAlias->volumeMax)) {
        if (reportError) {
            Com_Error(
                ERR_DROP,
                "\x15" "tried to blend between sound aliases '%s' and '%s', "
                "but they are looping and at least one of them has a random "
                "volume\n",
                alias->aliasName, secondaryAlias->aliasName);
        }
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00452ba0..0x00452c52.
 * Name and signature: exact same-module Mac symbol
 * MSS_PlayBlendedSoundAliases. A negative blend is a packed value: its
 * absolute fractional part remains the alias blend, while its absolute whole
 * part is a pitch percentage. Both original builds call floor separately for
 * the two decoded values. */
int32_t MSS_PlayBlendedSoundAliases(
    snd_alias_t *alias, snd_alias_t *secondaryAlias, float aliasBlend,
    int32_t effectId, const vec3_t position, int32_t timeShift)
{
    float absoluteBlend;

    if (alias == NULL || secondaryAlias == NULL)
        return 0;

    (void)MSS_ValidateSoundAliasBlend(alias, secondaryAlias, qtrue);

    if (aliasBlend < 0.0f) {
        absoluteBlend = fabs(aliasBlend);
        return MSS_PlaySoundAlias_Internal(
            alias, secondaryAlias, absoluteBlend - (float)floor(absoluteBlend),
            (float)floor(absoluteBlend) * MSS_ENCODED_PITCH_PERCENT_SCALE, effectId,
            position, NULL, timeShift);
    }

    return MSS_PlaySoundAlias_Internal(
        alias, secondaryAlias, aliasBlend, 1.0f, effectId,
        position, NULL, timeShift);
}

/* Source: CoDUOMP.exe 0x00452c60..0x00452c99.
 * Name and signature: exact same-module Mac symbol MSS_PlayLocalSoundAlias.
 * Alias selection is position-independent at vec3_origin; playback itself is
 * attached to the current listener origin and uses listener time as its
 * unique effect identifier. */
int32_t MSS_PlayLocalSoundAlias(const char *name, sndAliasBank_t bank)
{
    snd_alias_t *alias;

    if (name) {
        alias = Com_PickSoundAlias(name, bank, vec3_origin);
        if (alias) {
            return MSS_PlaySoundAlias_Internal(
                alias, alias, 0.0f, 0.0f, milesGlob.listenerTime,
                milesGlob.listenerOrigin, NULL, 0);
        }
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00452ca0..0x00452e2a.
 * Name and signature: exact same-module Mac symbol MSS_StartBackground.
 * Background index zero is music; indices one and two are the alternating
 * ambient slots. Their logical indices map directly to stream channels
 * 32..34. The fade record retains the selected target volume while the
 * channel starts from silence when a positive fade time is requested. */
void MSS_StartBackground(int32_t backgroundIndex, snd_alias_t *alias,
                         int32_t fadeTimeMsec)
{
    float volume;
    float pitch;
    int32_t channelIndex;
    mss_background_fade_t *fade;

    MSS_UpdatePause();

    if (MSS_IsAliasChannel3D(alias->channel)) {
        Com_Error(
            ERR_DROP,
            "\x15" "alias %s sound %s played as an ambient / music track "
            "uses a 3D channel type; should probably be channel 'local'\n",
            alias->aliasName, alias->soundFile);
    }
    if (alias->type != SND_ALIAS_TYPE_STREAMED) {
        Com_Error(
            ERR_DROP,
            "\x15" "alias %s sound %s played as an ambient / music track "
            "is not streamed; type must be 'streamed'\n",
            alias->aliasName, alias->soundFile);
    }

    volume = (alias->volumeMin + (float)(rand() * MSS_RANDOM_UNIT) * (alias->volumeMax - alias->volumeMin)) * MSS_ALIAS_VOLUME_SCALE;
    pitch = alias->pitchMin + (float)(rand() * MSS_RANDOM_UNIT) * (alias->pitchMax - alias->pitchMin);

    channelIndex = MSS_STREAM_CHANNEL_FIRST + backgroundIndex;
    if (!MSS_IsStreamChannelFree(channelIndex))
        MSS_StopStreamChannel(channelIndex);

    (void)MSS_StartAliasStreamOnChannel(
        alias, alias, 0.0f, MSS_EFFECT_ID_LIMIT, milesGlob.listenerOrigin,
        volume, pitch, 0, 0.0f, channelIndex);

    fade = &milesGlob.backgroundFades[backgroundIndex];
    fade->targetVolume = milesGlob.channelInfo[channelIndex].logicalVolume;
    if (fadeTimeMsec > 0) {
        fade->ratePerMsec = milesGlob.channelInfo[channelIndex].logicalVolume / fadeTimeMsec;
        milesGlob.channelInfo[channelIndex].logicalVolume = 0.0f;
    } else {
        fade->ratePerMsec = 0.0f;
    }
}

/* Source: CoDUOMP.exe 0x00452e30..0x00452eda.
 * Name and signature: exact same-module Mac symbol MSS_StopBackground.
 * An immediate stop releases the stream. A timed stop instead changes the
 * per-background fade target to silence and records a negative rate; the
 * ordinary sound update owns the eventual stream release. */
void MSS_StopBackground(int32_t backgroundIndex, int32_t fadeTimeMsec)
{
    if (MSS_IsStreamChannelFree(MSS_STREAM_CHANNEL_FIRST + backgroundIndex))
        return;

    if (fadeTimeMsec == 0) {
        MSS_StopStreamChannel(MSS_STREAM_CHANNEL_FIRST + backgroundIndex);
        return;
    }

    if (milesGlob.backgroundFades[backgroundIndex].targetVolume > 0.0f) {
        milesGlob.backgroundFades[backgroundIndex].ratePerMsec = -(milesGlob.backgroundFades[backgroundIndex].targetVolume / fadeTimeMsec);
        milesGlob.backgroundFades[backgroundIndex].targetVolume = 0.0f;
    }
}

/* Source: CoDUOMP.exe 0x00452ee0..0x00452f0b.
 * Name and signature: exact same-module Mac symbol MSS_PlayMusicAlias. Music
 * owns background slot zero and starts only while its stream channel is free. */
void MSS_PlayMusicAlias(snd_alias_t *alias)
{
    if (milesGlob.digitalDriver == NULL || alias == NULL)
        return;
    if (MSS_IsStreamChannelFree(
            MSS_STREAM_CHANNEL_FIRST + MSS_MUSIC_BACKGROUND_INDEX)) {
        MSS_StartBackground(
            MSS_MUSIC_BACKGROUND_INDEX, alias,
            MSS_BACKGROUND_FADE_IMMEDIATE_MSEC);
    }
}

/* Source: CoDUOMP.exe 0x00452f10..0x00452f1d.
 * Name and signature: exact same-module Mac symbol MSS_StopMusic. */
void MSS_StopMusic(int32_t fadeTimeMsec)
{
    MSS_StopBackground(MSS_MUSIC_BACKGROUND_INDEX, fadeTimeMsec);
}

/* Source: CoDUOMP.exe 0x00452f20..0x0045302f.
 * Name and signature: exact same-module Mac symbol MSS_PlayAmbientAlias.
 * Compatible aliases can reuse the active stream: only the channel's alias
 * pointers and target volume change. A different sound, loop mode, pitch
 * range, or alias channel crossfades through the other ambient background
 * slot instead. Alias names and sound-file names are interned pointers and
 * retain the executable's pointer-identity comparisons. */
void MSS_PlayAmbientAlias(snd_alias_t *alias, int32_t fadeTimeMsec)
{
    int32_t channelIndex;
    mss_background_fade_t *fade;

    if (milesGlob.digitalDriver == NULL || alias == NULL)
        return;

    /* Retail forms the fade pointer before the stream test and re-indexes
     * the channel record at each use (0x00452f45, 0x00452f5d). */
    channelIndex = MSS_STREAM_CHANNEL_FIRST + milesGlob.ambientBackgroundIndex;
    fade = &milesGlob.backgroundFades[milesGlob.ambientBackgroundIndex];
    if (!MSS_IsStreamChannelFree(channelIndex)) {
        snd_alias_t *const currentAlias = milesGlob.channelInfo[channelIndex].alias;

        if (currentAlias->aliasName == alias->aliasName)
            return;

        if (currentAlias->soundFile == alias->soundFile &&
            currentAlias->loop == alias->loop &&
            currentAlias->pitchMin == alias->pitchMin &&
            currentAlias->pitchMax == alias->pitchMax &&
            currentAlias->channel == alias->channel) {
            float targetVolume;

            milesGlob.channelInfo[channelIndex].alias = alias;
            milesGlob.channelInfo[channelIndex].secondaryAlias = alias;

            targetVolume = (alias->volumeMin + (float)(rand() * MSS_RANDOM_UNIT) * (alias->volumeMax - alias->volumeMin)) * MSS_ALIAS_VOLUME_SCALE;
            if (fadeTimeMsec != 0)
                fade->ratePerMsec = (targetVolume - fade->targetVolume) / fadeTimeMsec;
            else
                fade->ratePerMsec = 0.0f;
            fade->targetVolume = targetVolume;
            return;
        }
    }

    MSS_StopBackground(milesGlob.ambientBackgroundIndex, fadeTimeMsec);
    milesGlob.ambientBackgroundIndex =
        MSS_AMBIENT_BACKGROUND_FIRST_INDEX +
        MSS_AMBIENT_BACKGROUND_SECOND_INDEX - milesGlob.ambientBackgroundIndex;
    MSS_StartBackground(milesGlob.ambientBackgroundIndex, alias, fadeTimeMsec);
}

/* Source: CoDUOMP.exe 0x00453030..0x00453196.
 * Name and signature: exact same-module Mac symbol MSS_BeginRawSamples.
 * Raw PCM uses one Miles 2D sample and a 32-segment producer/consumer ring.
 * The explicit eight-byte alignment on the timing field reproduces MSVC's
 * i386 double alignment without a source-level padding member and remains
 * natural on 64-bit targets. */
void MSS_BeginRawSamples(int32_t sampleRate, int32_t sampleWidthBytes,
                         int32_t channelCount)
{
    mss_raw_sample_state_t *const raw = &milesGlob.rawSampleState;
    audio_sample_type_t sampleType;
    int32_t backendMinimum;
    raw->sample = AIL_allocate_sample_handle(milesGlob.digitalDriver);
    if (raw->sample == NULL) {
        Com_Error(
            ERR_DROP,
            "\x15" "MILES 2D sound sample allocation failed on raw channel\n");
    }

    raw->sampleRate = sampleRate;
    raw->sampleWidthBytes = sampleWidthBytes;
    raw->channelCount = channelCount;
    AIL_init_sample(raw->sample);

    if (channelCount == AUDIO_CHANNEL_COUNT_MONO) {
        sampleType = sampleWidthBytes == 1
                         ? AUDIO_SAMPLE_TYPE_MONO_8
                         : AUDIO_SAMPLE_TYPE_MONO_16;
    } else {
        sampleType = sampleWidthBytes == 1
                         ? AUDIO_SAMPLE_TYPE_STEREO_8
                         : AUDIO_SAMPLE_TYPE_STEREO_16;
    }
    AIL_set_sample_type(raw->sample, sampleType, 0);
    AIL_set_sample_playback_rate(raw->sample, sampleRate);
    AIL_set_sample_volume_pan(raw->sample, milesGlob.effectVolume, 0.5f);

    backendMinimum = AIL_minimum_sample_buffer_size(
        milesGlob.digitalDriver, sampleRate, sampleType);
    raw->segmentSize = MSS_RAW_MINIMUM_BUFFER_SIZE;
    if (backendMinimum > raw->segmentSize)
        raw->segmentSize = backendMinimum;

    raw->ringBuffer = Z_MallocInternal(
        (size_t)raw->segmentSize * MSS_RAW_BUFFER_COUNT);
    memset(raw->segmentReady, 0, sizeof(raw->segmentReady));
    raw->readSegmentIndex = 0;
    raw->writeSegmentIndex = 0;
    raw->writeSegmentOffset = 0;
    raw->sampleTimeBaseMsec = 0.0;
    /* Retail rereads the saved format fields and divides a binary32 1000
     * (0x0045311e..0x0045315d). */
    raw->sampleTimePerByteMsec =
        1000.0f / (raw->sampleRate * raw->sampleWidthBytes * raw->channelCount);
}

/* Source: CoDUOMP.exe 0x004531a0..0x004531d3.
 * Name and signature: exact same-module Mac symbol MSS_EndRawSamples. */
void MSS_EndRawSamples(void)
{
    mss_raw_sample_state_t *const raw = &milesGlob.rawSampleState;
    if (raw->sample == NULL)
        return;

    AIL_end_sample(raw->sample);
    AIL_release_sample_handle(raw->sample);
    raw->sample = NULL;
    Z_FreeInternal(raw->ringBuffer);
}

/* Source: CoDUOMP.exe 0x004531e0..0x00453216.
 * Name and signature: exact same-module Mac symbol MSS_RawSamplesTime.
 * Miles' byte position is unsigned; the Windows x87 conversion explicitly
 * adds 2^32 when its high bit is set before applying the millisecond scale. */
int32_t MSS_RawSamplesTime(void)
{
    if (!milesGlob.rawSampleState.sample)
        return 0;

    return AIL_sample_position(milesGlob.rawSampleState.sample) * milesGlob.rawSampleState.sampleTimePerByteMsec +
        milesGlob.rawSampleState.sampleTimeBaseMsec;
}

/* Source: CoDUOMP.exe 0x00453220..0x004532c2.
 * Name and signature: exact same-module Mac symbol MSS_UpdateRawSamples.
 * A ready producer segment is submitted only when Miles exposes one of its
 * internal sample buffers. The accumulated time base advances by exactly one
 * engine ring segment per successful submission. */
void MSS_UpdateRawSamples(void)
{
    mss_raw_sample_state_t *const raw = &milesGlob.rawSampleState;
    int32_t backendBufferIndex;
    if (raw->sample == NULL)
        return;

    AIL_set_sample_volume_pan(raw->sample, milesGlob.effectVolume, 0.5f);
    if (!raw->segmentReady[raw->readSegmentIndex])
        return;

    backendBufferIndex = AIL_sample_buffer_ready(raw->sample);
    if (backendBufferIndex == -1)
        return;

    raw->sampleTimeBaseMsec +=
        (double)raw->segmentSize * raw->sampleTimePerByteMsec;
    AIL_load_sample_buffer(
        raw->sample, backendBufferIndex,
        raw->ringBuffer +
            raw->readSegmentIndex * raw->segmentSize,
        raw->segmentSize);
    raw->segmentReady[raw->readSegmentIndex] = 0;
    raw->readSegmentIndex =
        (raw->readSegmentIndex + 1) % MSS_RAW_BUFFER_COUNT;
}

/* Source: CoDUOMP.exe 0x004532d0..0x004533c8.
 * Name and signature: exact same-module Mac symbol MSS_RawSamples. The input
 * is a genuinely untyped PCM byte stream because sampleWidthBytes selects its
 * element width. Producer writes block until the 32-segment ring exposes a
 * free segment, driving the ordinary Miles update exactly as the executable
 * does while waiting. */
void MSS_RawSamples(int32_t sampleFrameCount, int32_t sampleRate,
                    int32_t sampleWidthBytes, int32_t channelCount,
                    const void *sampleData)
{
    mss_raw_sample_state_t *raw;
    int32_t bytesRemaining;
    const uint8_t *source;

    source = sampleData;
    if (milesGlob.digitalDriver == NULL)
        return;

    raw = &milesGlob.rawSampleState;
    if (raw->sample == NULL) {
        MSS_BeginRawSamples(sampleRate, sampleWidthBytes, channelCount);
        if (raw->sample == NULL)
            return;
    }

    bytesRemaining = sampleFrameCount * sampleWidthBytes * channelCount;
    while (bytesRemaining != 0) {
        int32_t copyBytes;
        int32_t segmentSize;

        while (raw->segmentReady[raw->writeSegmentIndex])
            MSS_Update();

        /* Retail 0x0045335a multiplies into the index register: the segment size is a named local, so the
         * index's later-numbered CSE temporary ranks first in the product. */
        segmentSize = raw->segmentSize;
        copyBytes = segmentSize - raw->writeSegmentOffset;
        if (copyBytes > bytesRemaining)
            copyBytes = bytesRemaining;
        Com_Memcpy(
            raw->ringBuffer +
                raw->writeSegmentIndex * segmentSize +
                raw->writeSegmentOffset,
            source, (size_t)copyBytes);
        raw->writeSegmentOffset += copyBytes;
        source += copyBytes;
        bytesRemaining -= copyBytes;

        if (raw->writeSegmentOffset == raw->segmentSize) {
            raw->writeSegmentOffset = 0;
            raw->segmentReady[raw->writeSegmentIndex] = 1;
            raw->writeSegmentIndex =
                (raw->writeSegmentIndex + 1) % MSS_RAW_BUFFER_COUNT;
        }
    }
}

/* Source: CoDUOMP.exe 0x004533d0..0x0045341d.
 * Name and signature: exact same-module Mac symbol MSS_FadeAllSounds. A
 * zero-duration fade retains the target/current delta as the update rate;
 * when the target is exactly silent it also stops all active sounds. */
void MSS_FadeAllSounds(float targetVolume, int32_t durationMsec)
{
    milesGlob.masterVolume.target = targetVolume;
    milesGlob.masterVolume.ratePerMsec =
        targetVolume - milesGlob.masterVolume.current;
    if (durationMsec != 0) {
        milesGlob.masterVolume.ratePerMsec /= durationMsec;
    } else if (targetVolume == 0.0f) {
        MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
    }
}

/* Source: CoDUOMP.exe 0x00453420..0x004535da.
 * Name and signature: exact same-module Mac symbol MSS_FadeSelectSounds.
 * MSVC unrolled all ten alias-channel updates; the Mac body retains the
 * source loop over the same SND_ALIAS_CHANNEL_COUNT records. */
void MSS_FadeSelectSounds(
    const float targetVolumes[SND_ALIAS_CHANNEL_COUNT],
    int32_t durationMsec)
{
    int32_t channel;

    for (channel = 0;
         channel < SND_ALIAS_CHANNEL_COUNT; ++channel) {
        milesGlob.channelVolumes[channel].target = targetVolumes[channel];
        milesGlob.channelVolumes[channel].ratePerMsec = targetVolumes[channel] - milesGlob.channelVolumes[channel].current;
        if (durationMsec)
            milesGlob.channelVolumes[channel].ratePerMsec /= durationMsec;
    }
}

/* Source: CoDUOMP.exe 0x004535e0..0x00453758.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_PauseSounds. Menu-channel 2D samples and streams deliberately continue
 * while the game is paused; 3D channels have no corresponding menu exception. */
void MSS_PauseSounds(void)
{
    int32_t channelIndex;

    if (milesGlob.digitalDriver == NULL || milesGlob.paused)
        return;
    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        if (!MSS_Is2DChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].alias->channel !=
                SND_ALIAS_CHANNEL_MENU) {
            MSS_Pause2DChannel(channelIndex);
        }
    }

    for (channelIndex = 0;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        if (!MSS_Is3DChannelFree(channelIndex))
            MSS_Pause3DChannel(channelIndex);
    }
    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        if (!MSS_IsStreamChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].alias->channel !=
                SND_ALIAS_CHANNEL_MENU) {
            MSS_PauseStreamChannel(channelIndex);
        }
    }

    milesGlob.paused = qtrue;
    milesGlob.pauseStartTime = milesGlob.soundTime;
}

/* Source: CoDUOMP.exe 0x00453760..0x004538e2.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_UnpauseSounds. Only records carrying the per-channel pause latch resume;
 * their end times advance by the same wrapping 32-bit elapsed interval. */
void MSS_UnpauseSounds(void)
{
    int32_t timeShift;
    int32_t channelIndex;

    if (milesGlob.digitalDriver == NULL || !milesGlob.paused)
        return;

    timeShift = milesGlob.soundTime - milesGlob.pauseStartTime;
    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        if (!MSS_Is2DChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].paused) {
            MSS_Unpause2DChannel(channelIndex, timeShift);
        }
    }

    for (channelIndex = 0;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        if (!MSS_Is3DChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].paused) {
            MSS_Unpause3DChannel(channelIndex, timeShift);
        }
    }
    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        if (!MSS_IsStreamChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].paused) {
            MSS_UnpauseStreamChannel(channelIndex, timeShift);
        }
    }

    milesGlob.paused = qfalse;
    milesGlob.pauseStartTime = 0;
}

/* Source: CoDUOMP.exe 0x004538f0..0x00453a8a.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_UpdateLoopingSounds. A looping channel must be refreshed once per
 * sound frame; otherwise this pass stops it before advancing the frame tag. */
void MSS_UpdateLoopingSounds(void)
{
    int32_t channelIndex;

    if (milesGlob.digitalDriver == NULL || milesGlob.paused)
        return;

    for (channelIndex = 0;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        const mss_channel_info_t *const channel =
            &milesGlob.channelInfo[channelIndex];
        if (!MSS_Is3DChannelFree(channelIndex) &&
            channel->alias->loop != 0 &&
            channel->lastUpdateTime != milesGlob.lastSoundTime) {
            MSS_Stop3DChannel(channelIndex);
        }
    }

    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        const mss_channel_info_t *const channel =
            &milesGlob.channelInfo[channelIndex];
        if (!MSS_Is2DChannelFree(channelIndex) &&
            channel->alias->loop != 0 &&
            channel->lastUpdateTime != milesGlob.lastSoundTime) {
            MSS_Stop2DChannel(channelIndex);
        }
    }

    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        const mss_channel_info_t *const channel =
            &milesGlob.channelInfo[channelIndex];
        if (!MSS_IsStreamChannelFree(channelIndex) &&
            channel->alias->loop != 0 &&
            channel->lastUpdateTime != milesGlob.lastSoundTime) {
            MSS_StopStreamChannel(channelIndex);
        }
    }

    milesGlob.lastSoundTime = milesGlob.soundTime;
}

/* Source: CoDUOMP.exe 0x00453a90..0x00453b28.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_UpdateBackgroundVolume. Background streams use logical channels 32..34.
 * A downward fade that reaches an exactly silent target closes the stream. */
qboolean MSS_UpdateBackgroundVolume(int32_t backgroundIndex,
                                    int32_t elapsedMsec)
{
    const int32_t channelIndex =
        MSS_STREAM_CHANNEL_FIRST + backgroundIndex;
    float updatedVolume =
        elapsedMsec * milesGlob.backgroundFades[backgroundIndex].ratePerMsec +
        milesGlob.channelInfo[channelIndex].logicalVolume;

    if (milesGlob.backgroundFades[backgroundIndex].ratePerMsec > 0.0f) {
        if (updatedVolume > milesGlob.backgroundFades[backgroundIndex].targetVolume)
            updatedVolume = milesGlob.backgroundFades[backgroundIndex].targetVolume;
    } else if (updatedVolume < milesGlob.backgroundFades[backgroundIndex].targetVolume) {
        updatedVolume = milesGlob.backgroundFades[backgroundIndex].targetVolume;
        if (updatedVolume == 0.0f) {
            MSS_StopStreamChannel(channelIndex);
            return qfalse;
        }
    }

    milesGlob.channelInfo[channelIndex].lastUpdateTime = milesGlob.lastSoundTime;
    milesGlob.channelInfo[channelIndex].logicalVolume = updatedVolume;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00453b30..0x00453b73. Name and parameter
 * order: exact same-module Mac symbol MSS_UpdateVolume. Crossing the target
 * snaps to it and clears the rate; an in-progress value retains its rate. */
void MSS_UpdateVolume(mss_channel_volume_t *volume,
                      int32_t elapsedMsec)
{
    volume->current += elapsedMsec * volume->ratePerMsec;
    /* The x87 status test puts unordered rates on the nonnegative path. */
    if (volume->ratePerMsec < 0.0f) {
        if (volume->current < volume->target) {
            volume->current = volume->target;
            volume->ratePerMsec = 0.0f;
        }
    } else if (volume->current > volume->target) {
        volume->current = volume->target;
        volume->ratePerMsec = 0.0f;
    }
}

/* Source: CoDUOMP.exe 0x00453b80..0x0045408a.
 * Name and source-level factoring: exact same-module Mac symbol
 * MSS_UpdateMasterVolumes. MSVC inlined all eleven MSS_UpdateVolume calls;
 * the Mac body proves the original loop over the ten alias-channel records.
 * The public mss_volume cvar is clamped to [0,1] before it scales the fading
 * master volume, with unordered values deliberately left unchanged. */
void MSS_UpdateMasterVolumes(int32_t elapsedMsec)
{
    int32_t channel;

    for (channel = 0;
         channel < SND_ALIAS_CHANNEL_COUNT; ++channel) {
        MSS_UpdateVolume(&milesGlob.channelVolumes[channel], elapsedMsec);
    }

    if (milesGlob.masterVolume.ratePerMsec == 0.0f) {
        if (!mss_volume->modified)
            return;
    } else {
        MSS_UpdateVolume(&milesGlob.masterVolume, elapsedMsec);
        if (milesGlob.masterVolume.current == 0.0f &&
            milesGlob.masterVolume.ratePerMsec == 0.0f) {
            MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
        }
    }

    mss_volume->modified = qfalse;
    /* <windows.h> min/max: retail rereads the cvar value for each arm and
     * multiplies the clamped constant or value by the master volume. */
    milesGlob.effectVolume = max(0.0f, min(1.0f, mss_volume->value)) * milesGlob.masterVolume.current;
}

/* Source: CoDUOMP.exe 0x00454090..0x004541ca.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_AnyMasters. Free checks may reclaim completed streams as a side effect;
 * any still-active alias carrying the isMaster flag makes the result true. */
qboolean MSS_AnyMasters(void)
{
    int32_t channelIndex;

    for (channelIndex = 0;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        if (!MSS_Is3DChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].alias->isMaster)
            return qtrue;
    }

    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        if (!MSS_IsStreamChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].alias->isMaster)
            return qtrue;
    }

    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        if (!MSS_Is2DChannelFree(channelIndex) &&
            milesGlob.channelInfo[channelIndex].alias->isMaster)
            return qtrue;
    }
    return qfalse;
}

#pragma optimize("p", on)
void MSS_Update3DChannel(int32_t channelIndex)
{
    H3DSAMPLE sample;
    snd_alias_t *alias;
    snd_alias_t *secondaryAlias;
    float aliasBlend;
    float oneMinusBlend;
    float volume;
    float minimumDistance;
    float maximumDistance;
    float slaveVolume;
    float attenuation;
    volatile float distance;
    vec3_t position;

    /* Retail 0x004541d0 is float-consistent code: every float assignment is
     * stored and reloaded, and sqrt is the _CIsqrt call (0x004542a5); the
     * distance is narrowed once more before the assignment (0x004542aa). */
    alias = milesGlob.channelInfo[channelIndex].alias;
    secondaryAlias = milesGlob.channelInfo[channelIndex].secondaryAlias;
    aliasBlend = milesGlob.channelInfo[channelIndex].aliasBlend;
    volume = milesGlob.channelInfo[channelIndex].logicalVolume;
    sample = milesGlob.sampleHandles3D[channelIndex];

    MSS_GetCurrent3DPosition(milesGlob.channelInfo[channelIndex].effectId,
                             milesGlob.channelInfo[channelIndex].effectOffset, position);
    MSS_Set3DPosition(sample, position);

    oneMinusBlend = 1.0f - aliasBlend;
    minimumDistance = oneMinusBlend * alias->distanceMin + aliasBlend * secondaryAlias->distanceMin;
    maximumDistance = oneMinusBlend * alias->distanceMax + aliasBlend * secondaryAlias->distanceMax;

    distance = VectorDistance(position, milesGlob.listenerOrigin);
    attenuation = distance;
    attenuation = attenuation - minimumDistance;
    if (attenuation <= 0.0f) {
        attenuation = 1.0f;
    } else {
        attenuation = attenuation / (maximumDistance - minimumDistance);
        if (attenuation >= 1.0f)
            attenuation = 0.0f;
        else
            attenuation = 1.0f - attenuation;
    }
    volume = attenuation * volume;

    if (milesGlob.anyMasters && alias->isSlave) {
        slaveVolume = oneMinusBlend * alias->slavePercentage + aliasBlend * secondaryAlias->slavePercentage;
        if (volume > slaveVolume)
            volume = slaveVolume;
    }

    volume = volume * milesGlob.channelVolumes[alias->channel].current;
    AIL_set_3D_sample_volume(sample, milesGlob.effectVolume * volume);
}
#pragma optimize("", on)

/* Source: CoDUOMP.exe 0x00454390..0x00454418.
 * Name and helper structure: exact same-module Mac symbol
 * MSS_Update2DChannel. It applies the same master/slave ducking and volume
 * hierarchy as the 3D path, with a fixed centered pan. */
void MSS_Update2DChannel(int32_t channelIndex)
{
    HSAMPLE handle;
    snd_alias_t *alias = milesGlob.channelInfo[channelIndex].alias;
    float volume = milesGlob.channelInfo[channelIndex].logicalVolume;
    float blend = milesGlob.channelInfo[channelIndex].aliasBlend;

    handle = milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST];

    if (milesGlob.anyMasters && alias->isSlave) {
        blend = (1.0f - blend) * alias->slavePercentage +
            blend * milesGlob.channelInfo[channelIndex].secondaryAlias->slavePercentage;
        if (volume > blend)
            volume = blend;
    }

    AIL_set_sample_volume_pan(handle, (float)(volume * milesGlob.channelVolumes[alias->channel].current) * milesGlob.effectVolume, 0.5f);
}

/* Source: CoDUOMP.exe 0x00454420..0x0045452e.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_UpdateStreamChannel. Dedicated stream slots 0..4 first advance their
 * background fade; positional streams then refresh their effect-relative
 * position and pan before the shared master/slave volume hierarchy applies. */
void MSS_UpdateStreamChannel(int32_t channelIndex,
                             int32_t elapsedMsec)
{
    snd_alias_t *alias;
    snd_alias_t *secondaryAlias;
    float aliasBlend;
    float volume;
    float pan;
    float slaveVolume;
    HSTREAM stream;

    if (channelIndex < MSS_ALIAS_STREAM_CHANNEL_FIRST &&
        !MSS_UpdateBackgroundVolume(channelIndex - MSS_STREAM_CHANNEL_FIRST, elapsedMsec)) {
        return;
    }

    secondaryAlias = milesGlob.channelInfo[channelIndex].secondaryAlias;
    aliasBlend = milesGlob.channelInfo[channelIndex].aliasBlend;
    volume = milesGlob.channelInfo[channelIndex].logicalVolume;
    stream = milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST];
    alias = milesGlob.channelInfo[channelIndex].alias;
    pan = 0.5f;

    if (milesGlob.streamChannels[channelIndex - MSS_STREAM_CHANNEL_FIRST].is3D) {
        MSS_GetCurrent3DPosition(milesGlob.channelInfo[channelIndex].effectId,
                                 milesGlob.channelInfo[channelIndex].effectOffset,
                                 milesGlob.streamChannels[channelIndex - MSS_STREAM_CHANNEL_FIRST].position);
        MSS_SpatializeStream(channelIndex - MSS_STREAM_CHANNEL_FIRST, &volume, &pan);
    }

    if (milesGlob.anyMasters && alias->isSlave) {
        slaveVolume = (1.0f - aliasBlend) * alias->slavePercentage + aliasBlend * secondaryAlias->slavePercentage;
        if (volume > slaveVolume)
            volume = slaveVolume;
    }

    volume *= milesGlob.channelVolumes[alias->channel].current;
    AIL_set_stream_volume_pan(stream, milesGlob.effectVolume * volume, pan);
}

/* Source: CoDUOMP.exe 0x00454530..0x0045464f.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_UpdateAllChannels. The master-alias latch is sampled before any channel
 * volumes are updated so every active family uses one consistent ducking
 * decision for the frame. */
void MSS_UpdateAllChannels(int32_t elapsedMsec)
{
    int32_t channelIndex;

    milesGlob.anyMasters = MSS_AnyMasters();

    for (channelIndex = 0;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        if (!MSS_Is3DChannelFree(channelIndex))
            MSS_Update3DChannel(channelIndex);
    }

    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        if (!MSS_IsStreamChannelFree(channelIndex))
            MSS_UpdateStreamChannel(channelIndex, elapsedMsec);
    }

    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        if (!MSS_Is2DChannelFree(channelIndex))
            MSS_Update2DChannel(channelIndex);
    }
}

/* Source: CoDUOMP.exe pointer table 0x005ca2e8 and strings
 * 0x0059b86c..0x0059b977. The table is stored in reverse address order but
 * indexes these room-type names in the source order below.
 * Defined here: retail emits the names between
 * MSS_BeginRawSamples' and MSS_RoomTypeFromString's literals (0x0059b888..
 * 0x0059b977) and lays .data out as mss_eaxApply* (0x005ca2dc) then this table. */
const char *mss_roomTypeNames[MSS_ROOM_TYPE_COUNT] = {
    "generic",       "paddedcell",  "room",          "bathroom",
    "livingroom",    "stoneroom",   "auditorium",    "concerthall",
    "cave",          "arena",       "hangar",        "carpetedhallway",
    "hallway",       "stonecorridor", "alley",       "forest",
    "city",          "mountains",   "quarry",        "plain",
    "parkinglot",    "sewerpipe",   "underwater",    "drugged",
    "dizzy",         "psychotic"
};

/* Source: CoDUOMP.exe 0x00454650..0x004546c2.
 * Name and signature: exact same-module Mac symbol MSS_RoomTypeFromString.
 * Numeric input and case-insensitive symbolic input share the 0..25 Miles
 * room-type range; invalid input prints the complete accepted-name list. */
int32_t MSS_RoomTypeFromString(const char *roomType)
{
    int32_t roomTypeIndex;

    if (roomType[0] >= '0' && roomType[0] <= '9') {
        roomTypeIndex = atoi(roomType);
        if (roomTypeIndex >= 0 && roomTypeIndex < sizeof(mss_roomTypeNames) / sizeof(mss_roomTypeNames[0]))
            return roomTypeIndex;
    } else {
        for (roomTypeIndex = 0; roomTypeIndex < sizeof(mss_roomTypeNames) / sizeof(mss_roomTypeNames[0]); ++roomTypeIndex) {
            if (!stricmp(roomType, mss_roomTypeNames[roomTypeIndex]))
                return roomTypeIndex;
        }
    }

    Com_Printf(
        "roomtype must be an integer from 0 to %i, or one of the following strings:\n",
        sizeof(mss_roomTypeNames) / sizeof(mss_roomTypeNames[0]) - 1);
    for (roomTypeIndex = 0; roomTypeIndex < sizeof(mss_roomTypeNames) / sizeof(mss_roomTypeNames[0]); ++roomTypeIndex)
        Com_Printf("  %s\n", mss_roomTypeNames[roomTypeIndex]);
    return 0;
}

/* Source: CoDUOMP.exe 0x004546d0..0x00454813.
 * Name and parameter order: exact same-module Mac symbol
 * MSS_SetEnvironmentEffects. With EAX active this boundary handles only the
 * explicit underwater override; ordinary environment selection remains with
 * the EAX manager. Without EAX, Miles receives every requested room type. */
void MSS_SetEnvironmentEffects(const char *roomType, float reverbLevel,
                               int32_t fadeMsec)
{
    int32_t roomTypeIndex;

    /* Retail expands the room-type update separately in the underwater and
     * non-EAX paths (0x004546f9, 0x004547b9); only their tails are shared. */
    if (mss_eaxSupported) {
        if (strcmp(roomType, "underwater") == 0) {
            mss_underwaterEffectActive = qtrue;
            roomTypeIndex = MSS_RoomTypeFromString(roomType);
            AIL_set_digital_master_room_type(milesGlob.digitalDriver, roomTypeIndex);
            AIL_set_3D_room_type(milesGlob.provider3D, roomTypeIndex);
            milesGlob.environment.roomType = roomTypeIndex;
            milesGlob.environment.reverbTarget = reverbLevel;
            if (fadeMsec < 1)
                fadeMsec = 1;
            milesGlob.environment.reverbRate = (reverbLevel - milesGlob.environment.reverbLevel) / fadeMsec;
        } else if (mss_underwaterEffectActive) {
            int32_t channelIndex;

            mss_underwaterEffectActive = qfalse;
            for (channelIndex = 0;
                 channelIndex < milesGlob.max3DChannels; ++channelIndex) {
                if (!MSS_Is3DChannelFree(channelIndex)) {
                    AIL_set_3D_sample_effects_level(
                        milesGlob.sampleHandles3D[channelIndex], 1.0f);
                }
            }
        }
    } else if (milesGlob.digitalDriver != NULL) {
        roomTypeIndex = MSS_RoomTypeFromString(roomType);
        AIL_set_digital_master_room_type(milesGlob.digitalDriver, roomTypeIndex);
        AIL_set_3D_room_type(milesGlob.provider3D, roomTypeIndex);
        milesGlob.environment.roomType = roomTypeIndex;
        milesGlob.environment.reverbTarget = reverbLevel;
        if (fadeMsec < 1)
            fadeMsec = 1;
        milesGlob.environment.reverbRate = (reverbLevel - milesGlob.environment.reverbLevel) / fadeMsec;
    }
}

/* Source: CoDUOMP.exe 0x00454820..0x00454a5e.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_UpdateRoomEffects. Modified room cvars restart the environment fade;
 * an active fade then propagates its wet level to every live channel family. */
void MSS_UpdateRoomEffects(int32_t elapsedMsec)
{
    int32_t channelIndex;

    if (mss_roomtype->modified || mss_wetlevel->modified) {
        mss_roomtype->modified = qfalse;
        mss_wetlevel->modified = qfalse;
        /* Retail tests 1.0 against the value first (0x0045483c): the CRT
         * __max/__min macros, not Com_ClampFloat. */
        MSS_SetEnvironmentEffects(mss_roomtype->string, __max(0.0f, __min(1.0f, mss_wetlevel->value)), 0);
    }

    if (milesGlob.environment.reverbRate == 0.0f)
        return;

    milesGlob.environment.reverbLevel = elapsedMsec * milesGlob.environment.reverbRate + milesGlob.environment.reverbLevel;
    if (milesGlob.environment.reverbRate < 0.0f) {
        if (milesGlob.environment.reverbLevel <= milesGlob.environment.reverbTarget) {
            milesGlob.environment.reverbLevel = milesGlob.environment.reverbTarget;
            milesGlob.environment.reverbRate = 0.0f;
        }
    } else if (milesGlob.environment.reverbLevel >= milesGlob.environment.reverbTarget) {
        milesGlob.environment.reverbLevel = milesGlob.environment.reverbTarget;
        milesGlob.environment.reverbRate = 0.0f;
    }

    for (channelIndex = 0;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        if (!MSS_Is3DChannelFree(channelIndex)) {
            AIL_set_3D_sample_effects_level(
                milesGlob.sampleHandles3D[channelIndex], milesGlob.environment.reverbLevel);
        }
    }

    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        if (!MSS_Is2DChannelFree(channelIndex)) {
            AIL_set_sample_reverb_levels(
                milesGlob.sampleHandles2D[
                    channelIndex - MSS_2D_CHANNEL_FIRST],
                1.0f, milesGlob.environment.reverbLevel);
        }
    }

    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        if (!MSS_IsStreamChannelFree(channelIndex)) {
            AIL_set_stream_reverb_levels(
                milesGlob.streamHandles[
                    channelIndex - MSS_STREAM_CHANNEL_FIRST],
                1.0f, milesGlob.environment.reverbLevel);
        }
    }
}

/* Source: CoDUOMP.exe 0x00454a60..0x00454c76.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_UpdateTimeScale. Non-positive timescale is treated as normal speed;
 * every live channel's current Miles playback rate is rescaled by new/old. */
void MSS_UpdateTimeScale(void)
{
    float newScale = com_timescale->value;
    float rateScale;
    int32_t channelIndex;
    if (newScale <= 0.0f)
        newScale = 1.0f;
    if (newScale == milesGlob.playbackRateScale)
        return;

    rateScale = newScale / milesGlob.playbackRateScale;
    milesGlob.playbackRateScale = newScale;

    for (channelIndex = 0;
         channelIndex < milesGlob.max3DChannels; ++channelIndex) {
        if (!MSS_Is3DChannelFree(channelIndex)) {
            H3DSAMPLE const sample =
                milesGlob.sampleHandles3D[channelIndex];
            const int32_t playbackRate =
                AIL_3D_sample_playback_rate(sample);
            AIL_set_3D_sample_playback_rate(
                sample, FastRound((float)(
                    (long double)playbackRate *
                    (long double)rateScale)));
        }
    }

    for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
         channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
        if (!MSS_IsStreamChannelFree(channelIndex)) {
            HSTREAM const stream =
                milesGlob.streamHandles[
                    channelIndex - MSS_STREAM_CHANNEL_FIRST];
            const int32_t playbackRate = AIL_stream_playback_rate(stream);
            AIL_set_stream_playback_rate(
                stream, FastRound((float)(
                    (long double)playbackRate *
                    (long double)rateScale)));
        }
    }

    for (channelIndex = MSS_2D_CHANNEL_FIRST;
         channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
        if (!MSS_Is2DChannelFree(channelIndex)) {
            HSAMPLE const sample =
                milesGlob.sampleHandles2D[
                    channelIndex - MSS_2D_CHANNEL_FIRST];
            const int32_t playbackRate = AIL_sample_playback_rate(sample);
            AIL_set_sample_playback_rate(
                sample, FastRound((float)(
                    (long double)playbackRate *
                    (long double)rateScale)));
        }
    }
}

/* Source: CoDUOMP.exe 0x00454c80..0x00454ca8 and same-module Mac function
 * MSS_UpdatePause at code offset 0x2c1e0. MSVC also inlined the same body at
 * 0x00452ca0..0x00452cd3 and 0x00454d37..0x00454d5a. */
void MSS_UpdatePause(void)
{
    const qboolean shouldPause = cl_paused->integer != 0;
    if (shouldPause == milesGlob.paused)
        return;
    if (shouldPause)
        MSS_PauseSounds();
    else
        MSS_UnpauseSounds();
}

/* Source: CoDUOMP.exe 0x00454cb0..0x00454dc7.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_Update. The Win32 compiler inlines Sys_Milliseconds and a copy of
 * MSS_UpdatePause, while retaining the separate function above, and keeps
 * MSS_Restore's save-data argument live in EBX; the Mac body proves the
 * ordinary source interfaces used here. */
void MSS_Update(void)
{
    int32_t elapsedMsec;

    if (milesGlob.digitalDriver == NULL)
        return;

    milesGlob.cpuPercent = AIL_digital_CPU_percent(milesGlob.digitalDriver);
    if (com_statmon->integer != 0 &&
        milesGlob.cpuPercent > MSS_SOUND_CPU_WARNING_THRESHOLD_PERCENT) {
        StatMon_Warning(MSS_SOUND_CPU_WARNING_ENTRY,
                        MSS_SOUND_CPU_WARNING_DURATION_MSEC,
                        "gfx/2d/warning@soundcpu.jpg");
    }

    elapsedMsec = Sys_Milliseconds() - milesGlob.soundTime;
    milesGlob.soundTime += elapsedMsec;

    MSS_UpdatePause();
    MSS_UpdateMasterVolumes(elapsedMsec);
    if (!milesGlob.paused) {
        if (milesGlob.restoreBuffer != NULL) {
            MSS_Restore(milesGlob.restoreBuffer, milesGlob.restoreSize);
            Z_FreeInternal(milesGlob.restoreBuffer);
            milesGlob.restoreBuffer = NULL;
            milesGlob.restoreSize = 0;
        }
        MSS_UpdateTimeScale();
        MSS_UpdateRoomEffects(elapsedMsec);
        MSS_UpdateAllChannels(elapsedMsec);
    }
    MSS_UpdateRawSamples();
}

/* Source: CoDUOMP.exe 0x00454dd0..0x00454f57.
 * Name and source-level helper structure: exact same-module Mac symbol
 * MSS_StopSounds. The flag names describe their directly proven preserve
 * behavior; zero stops every channel and restores the generic dry room. */
void MSS_StopSounds(uint32_t flags)
{
    if (milesGlob.digitalDriver == NULL)
        return;

    if ((flags & MSS_STOP_PRESERVE_2D_AND_3D) == 0) {
        int32_t channelIndex;
        for (channelIndex = MSS_2D_CHANNEL_FIRST;
             channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
            if (!MSS_Is2DChannelFree(channelIndex))
                MSS_Stop2DChannel(channelIndex);
        }

        for (channelIndex = 0;
             channelIndex < milesGlob.max3DChannels; ++channelIndex) {
            if (!MSS_Is3DChannelFree(channelIndex))
                MSS_Stop3DChannel(channelIndex);
        }
    }

    {
        const int32_t musicChannel =
            MSS_STREAM_CHANNEL_FIRST + MSS_MUSIC_BACKGROUND_INDEX;
        const int32_t firstAmbientChannel =
            MSS_STREAM_CHANNEL_FIRST + MSS_AMBIENT_BACKGROUND_FIRST_INDEX;
        const int32_t secondAmbientChannel =
            MSS_STREAM_CHANNEL_FIRST + MSS_AMBIENT_BACKGROUND_SECOND_INDEX;
        int32_t channelIndex;
        for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
             channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
            if (MSS_IsStreamChannelFree(channelIndex))
                continue;
            if ((flags & MSS_STOP_PRESERVE_MUSIC) != 0 &&
                channelIndex == musicChannel) {
                continue;
            }
            if ((flags & MSS_STOP_PRESERVE_AMBIENT) != 0 &&
                (channelIndex == firstAmbientChannel ||
                 channelIndex == secondAmbientChannel)) {
                continue;
            }
            MSS_StopStreamChannel(channelIndex);
        }
    }

    if ((flags & MSS_STOP_PRESERVE_ROOM_EFFECTS) == 0)
        MSS_SetEnvironmentEffects("generic", MSS_DRY_REVERB_LEVEL,
                                  MSS_ENVIRONMENT_FADE_IMMEDIATE_MSEC);
}

/* Source: CoDUOMP.exe 0x00454f60..0x00455167.
 * Name and source-level structure: exact same-module Mac symbol
 * MSS_LoadSoundFile. Compatible WAV payloads are retained byte-for-byte;
 * files exceeding the active output format are converted through Miles after
 * rate, bit depth, and channel count are reduced exactly as in the Windows
 * instruction flow. */
snd_alias_sound_file_t *MSS_LoadSoundFile(const char *filename)
{
    const char *path;
    void *fileData;
    audio_sound_info_t sourceInfo;
    snd_alias_sound_file_t *soundFile;
    uint32_t sampleRate;
    uint32_t sampleCount;
    int32_t sampleBits;
    int32_t channelCount;
    audio_sample_type_t sampleType;
    int32_t processedSize;

    if (milesGlob.digitalDriver == NULL)
        return NULL;

    path = va("sound/%s", filename);
    if (FS_ReadFile(path, &fileData) < 0) {
        Com_Printf("^1Sound file '%s' not found\n", path);
        return NULL;
    }

    if (AIL_WAV_info(fileData, &sourceInfo) == AUDIO_WAV_INFO_INVALID) {
        Com_Printf("Sound file '%s' is in an invalid or corrupted format\n", path);
        FS_FreeFile(fileData);
        return NULL;
    }

    if (sourceInfo.publicInfo.sampleRate <= (uint32_t)milesGlob.sampleRate &&
        (sourceInfo.publicInfo.bitsPerSample <= milesGlob.sampleBits ||
         sourceInfo.publicInfo.formatTag == AUDIO_WAVE_FORMAT_IMA_ADPCM) &&
        sourceInfo.publicInfo.channelCount <= milesGlob.channelCount) {
        soundFile = MSS_Alloc(sizeof(*soundFile) + sourceInfo.publicInfo.dataLength);
        *soundFile = sourceInfo.publicInfo;
        soundFile->data = soundFile + 1;
        soundFile->initialData = soundFile + 1;
        Com_Memcpy(soundFile->data, sourceInfo.publicInfo.data, sourceInfo.publicInfo.dataLength);
    } else {
        sampleRate = sourceInfo.publicInfo.sampleRate;
        sampleCount = sourceInfo.publicInfo.sampleCount;
        while (sampleRate > (uint32_t)milesGlob.sampleRate) {
            sampleRate >>= 1;
            sampleCount >>= 1;
        }

        /* Retail stores the global first and replaces it (0x004550ac). */
        sampleBits = min(milesGlob.sampleBits, sourceInfo.publicInfo.bitsPerSample);
        channelCount = min(milesGlob.channelCount, sourceInfo.publicInfo.channelCount);

        sampleType = MSS_SampleType(
            sourceInfo.publicInfo.formatTag, sampleBits, channelCount);
        processedSize = AIL_size_processed_digital_audio(
            sampleRate, sampleType, AUDIO_PROCESS_SINGLE_BUFFER,
            &sourceInfo);
        soundFile = MSS_Alloc(sizeof(*soundFile) + processedSize);
        soundFile->formatTag = sourceInfo.publicInfo.formatTag;
        soundFile->data = soundFile + 1;
        soundFile->dataLength = processedSize;
        soundFile->sampleRate = sampleRate;
        soundFile->bitsPerSample = sampleBits;
        soundFile->channelCount = channelCount;
        soundFile->sampleCount = sampleCount;
        soundFile->blockSize = sourceInfo.publicInfo.blockSize;
        soundFile->initialData = soundFile + 1;
        AIL_process_digital_audio(
            soundFile->data, processedSize, sampleRate, sampleType,
            AUDIO_PROCESS_SINGLE_BUFFER, &sourceInfo);
    }

    FS_FreeFile(fileData);
    return soundFile;
}

/* Source: CoDUOMP.exe 0x00455170. Name and source interface: exact
 * same-module Mac symbol MSS_UnloadSoundFile. MSS_Free is intentionally a
 * no-op for hunk allocations, so MSVC reduces this body to RET. */
void MSS_UnloadSoundFile(snd_alias_sound_file_t *soundFile)
{
    MSS_Free(soundFile);
}

/* Source: CoDUOMP.exe 0x00455180..0x00455186.
 * Name: exact same-module Mac symbol MSS_GetSoundFileSize. Native builds use
 * their widened metadata extent; the i386 static assertion retains 0x24. */
int32_t MSS_GetSoundFileSize(const snd_alias_sound_file_t *soundFile)
{
    return (int32_t)(sizeof(*soundFile) + soundFile->dataLength);
}

/* Source: CoDUOMP.exe 0x00455190..0x004551b7.
 * Name and source structure: exact same-module Mac symbol MSS_InitFailed.
 * The renderer's r_vc_compile mode 2 builds visibility data and quits; sound
 * initialization is dispensable in that tool-like run, so the original
 * deliberately suppresses the ordinary failure message there. */
void MSS_InitFailed(void)
{
    cvar_t *const lightVisCompile =
        Cvar_Get("r_vc_compile", "0", CVAR_NONE);
    if (lightVisCompile->integer != MSS_LIGHT_VIS_COMPILE_AND_QUIT_MODE)
        Com_Printf("Miles sound system initialization failed\n");
}

/* Source: CoDUOMP.exe 0x004551c0..0x00455594.
 * Name and source-level loop structure: exact same-module Mac symbol
 * MSS_Init. Windows additionally selects the "miles" redistribution folder;
 * the AIL_startup macro first registers AIL_shutdown with atexit. */
void MSS_Init(void)
{
    int32_t channel;

    Com_Printf("\n------- Miles sound system initialization -------\n");

    mss_q3fs = Cvar_Get("mss_q3fs", "1", CVAR_LATCH);
    if (mss_q3fs->integer != 0) {
        AIL_set_file_callbacks(
            MSS_FileOpenCallback, MSS_FileCloseCallback,
            MSS_FileSeekCallback, MSS_FileReadCallback);
    }
    AIL_set_redist_directory("miles");
    if (!AIL_startup()) {
        MSS_InitFailed();
        return;
    }

    mss_errorOnMissing =
        Cvar_Get("mss_errorOnMissing", "1", CVAR_ARCHIVE);
    mss_khz = Cvar_Get("mss_khz", "44", CVAR_ARCHIVE | CVAR_LATCH);
    mss_bits = Cvar_Get("mss_bits", "16", CVAR_ARCHIVE | CVAR_LATCH);
    mss_stereo = Cvar_Get("mss_stereo", "1", CVAR_ARCHIVE | CVAR_LATCH);
    mss_3d_provider = Cvar_Get("mss_3d_provider", AUDIO_BACKEND_MILES_PROVIDER_NAME, CVAR_ARCHIVE | CVAR_LATCH);
    mss_volume = Cvar_Get("mss_volume", "0.8", CVAR_ARCHIVE);
    mss_roomtype = Cvar_Get("mss_roomtype", "0", CVAR_CHEAT);
    mss_wetlevel = Cvar_Get("mss_wetlevel", "0", CVAR_CHEAT);

    if (!MSS_Init2D()) {
        AIL_shutdown();
        memset(&milesGlob, 0, sizeof(milesGlob));
        MSS_InitFailed();
        return;
    }
    if (!MSS_Init3DProvider(mss_3d_provider->string, qtrue)) {
        AIL_shutdown();
        memset(&milesGlob, 0, sizeof(milesGlob));
        MSS_InitFailed();
        return;
    }

    MSS_InitChannels();
    milesGlob.masterVolume.current = MSS_FULL_VOLUME;
    milesGlob.masterVolume.target = MSS_FULL_VOLUME;
    milesGlob.masterVolume.ratePerMsec = MSS_SILENT_VOLUME;
    for (channel = 0;
         channel < SND_ALIAS_CHANNEL_COUNT; ++channel) {
        milesGlob.channelVolumes[channel].current = MSS_FULL_VOLUME;
        milesGlob.channelVolumes[channel].target = MSS_FULL_VOLUME;
        milesGlob.channelVolumes[channel].ratePerMsec = MSS_SILENT_VOLUME;
    }

    milesGlob.soundTime = (int32_t)Sys_Milliseconds();
    milesGlob.lastSoundTime = milesGlob.soundTime;
    milesGlob.anyMasters = qfalse;
    milesGlob.effectVolume = max(0.0f, min(1.0f, mss_volume->value));
    Com_Printf("------- Miles successfully initialized -------\n");
}

/* Source: CoDUOMP.exe 0x004555a0..0x004556bf.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_Shutdown. The Win32 compiler inlines the two Com_UnloadSoundAliases
 * calls around their shared MSS alias-release helper. Retail frees the
 * restore buffer without clearing the pointer before its driver-null return. */
void MSS_Shutdown(void)
{
    if (milesGlob.restoreBuffer != NULL)
        Z_FreeInternal(milesGlob.restoreBuffer);

    if (milesGlob.digitalDriver == NULL)
        return;

    MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
    Com_UnloadSoundAliases(SND_ALIAS_BANK_CGAME);
    Com_UnloadSoundAliases(SND_ALIAS_BANK_COMMON);

    AIL_close_3D_provider(milesGlob.provider3D);
    milesGlob.provider3D = 0;
    if (mss_eaxSupported) {
        ReleaseEAXManager();
        mss_eaxSupported = qfalse;
    }

    AIL_shutdown();
    memset(&milesGlob, 0, sizeof(milesGlob));
}

/* Source: CoDUOMP.exe 0x004556c0..0x004556dd. Name and source structure: exact same-module
 * Mac symbol MSS_ErrorCleanup. This path deliberately leaves restoreSize
 * untouched while making repeated cleanup safe. */
void MSS_ErrorCleanup(void)
{
    if (milesGlob.restoreBuffer != NULL) {
        Z_FreeInternal(milesGlob.restoreBuffer);
        milesGlob.restoreBuffer = NULL;
    }
}

/* Source: CoDUOMP.exe 0x004556e0..0x004556f2. Windows-only role name: this
 * WM_CREATE path passes the native game-window handle to Miles after the
 * digital driver exists. The Mac build has no corresponding function. */
void MSS_SetWindowHandle(void *windowHandle)
{
    if (milesGlob.digitalDriver != NULL)
        AIL_set_DirectSound_HWND(milesGlob.digitalDriver, windowHandle);
}

/* Source: CoDUOMP.exe 0x00455700..0x0045573e.
 * Name and source structure: exact same-module Mac symbol MSS_Write. */
int32_t MSS_Write(uint8_t *buffer, int32_t offset,
                  int32_t bufferSize, const void *source,
                  int32_t byteCount)
{
    if (offset + byteCount > bufferSize) {
        Com_Error(ERR_DROP,
                  "\x15" "buffer overflow while saving sound state: "
                  "more than %i bytes used\n",
                  bufferSize);
    }
    memcpy(buffer + offset, source, byteCount);
    return offset + byteCount;
}

/* Source: CoDUOMP.exe 0x00455740..0x0045577e.
 * Name and source structure: exact same-module Mac symbol MSS_Read. */
int32_t MSS_Read(const uint8_t *buffer, int32_t offset,
                 int32_t bufferSize, void *destination,
                 int32_t byteCount)
{
    if (offset + byteCount > bufferSize) {
        Com_Error(ERR_DROP,
                  "\x15" "buffer overflow while restoring sound state: "
                  "probably due to an old or corrupt savegame\n");
    }
    memcpy(destination, buffer + offset, byteCount);
    return offset + byteCount;
}

/* Source: CoDUOMP.exe 0x00455780..0x00455875.
 * Name and field sequence: exact same-module Mac symbol MSS_SaveChanInfo.
 * Only persistent channel identity, timing, gain, blend, and spatial offset
 * are serialized; live Miles handles and alias pointers are reconstructed by
 * the channel-type-specific restore routines. Both retail architectures copy
 * the two- and one-byte address prefixes of the full-width runtime identity
 * fields directly, so the original save representation is endian-dependent. */
int32_t MSS_SaveChanInfo(uint8_t *buffer, int32_t offset,
                         int32_t bufferSize,
                         const mss_channel_info_t *channelInfo)
{
    offset = MSS_Write(buffer, offset, bufferSize,
                       &channelInfo->effectId,
                       MSS_SAVED_EFFECT_ID_BYTE_COUNT);
    offset = MSS_Write(buffer, offset, bufferSize,
                       &channelInfo->aliasChannel,
                       MSS_SAVED_ALIAS_CHANNEL_BYTE_COUNT);
    offset = MSS_Write(buffer, offset, bufferSize,
                       &channelInfo->endTime,
                       sizeof(channelInfo->endTime));
    offset = MSS_Write(buffer, offset, bufferSize,
                       &channelInfo->logicalVolume,
                       sizeof(channelInfo->logicalVolume));
    offset = MSS_Write(buffer, offset, bufferSize,
                       &channelInfo->aliasBlend,
                       sizeof(channelInfo->aliasBlend));
    return MSS_Write(buffer, offset, bufferSize,
                     channelInfo->effectOffset,
                     sizeof(channelInfo->effectOffset));
}

/* Source: CoDUOMP.exe 0x00455880..0x0045597d.
 * Name and field sequence: exact same-module Mac symbol
 * MSS_RestoreChanInfo. The original clears the complete runtime record before
 * restoring the portable subset serialized by MSS_SaveChanInfo. */
int32_t MSS_RestoreChanInfo(const uint8_t *buffer, int32_t offset,
                            int32_t bufferSize,
                            mss_channel_info_t *channelInfo)
{
    memset(channelInfo, 0, sizeof(*channelInfo));
    offset = MSS_Read(buffer, offset, bufferSize,
                      &channelInfo->effectId,
                      MSS_SAVED_EFFECT_ID_BYTE_COUNT);
    offset = MSS_Read(buffer, offset, bufferSize,
                      &channelInfo->aliasChannel,
                      MSS_SAVED_ALIAS_CHANNEL_BYTE_COUNT);
    offset = MSS_Read(buffer, offset, bufferSize,
                      &channelInfo->endTime,
                      sizeof(channelInfo->endTime));
    offset = MSS_Read(buffer, offset, bufferSize,
                      &channelInfo->logicalVolume,
                      sizeof(channelInfo->logicalVolume));
    offset = MSS_Read(buffer, offset, bufferSize,
                      &channelInfo->aliasBlend,
                      sizeof(channelInfo->aliasBlend));
    return MSS_Read(buffer, offset, bufferSize,
                    channelInfo->effectOffset,
                    sizeof(channelInfo->effectOffset));
}

/* Source: CoDUOMP.exe 0x00455980..0x00455b50.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_Save3DChannel. Alias-table indices use the original 16-bit save
 * representation; zero means that the channel cannot be restored. */
int32_t MSS_Save3DChannel(uint8_t *buffer, int32_t offset,
                          int32_t bufferSize, int32_t channelIndex)
{
    H3DSAMPLE sample;
    int32_t primaryAliasIndex;
    int32_t secondaryAliasIndex;
    uint32_t sampleOffset;
    uint32_t sampleLength;
    int32_t playbackRate;
    mss_3d_channel_save_t savedState;
    float sampleVolume;

    if (MSS_Is3DChannelFree(channelIndex))
        return offset;

    sample = milesGlob.sampleHandles3D[channelIndex];
    primaryAliasIndex =
        Com_SoundAliasIndex(milesGlob.channelInfo[channelIndex].alias, SND_ALIAS_BANK_CGAME);
    if (primaryAliasIndex == 0)
        return offset;
    secondaryAliasIndex =
        Com_SoundAliasIndex(milesGlob.channelInfo[channelIndex].secondaryAlias, SND_ALIAS_BANK_CGAME);
    if (secondaryAliasIndex == 0)
        return offset;

    sampleOffset = AIL_3D_sample_offset(sample);
    sampleLength = AIL_3D_sample_length(sample);
    playbackRate = AIL_3D_sample_playback_rate(sample);
    if (sampleLength == 0 || playbackRate == 0)
        return offset;

    savedState.startFraction = (float)sampleOffset / sampleLength;
    savedState.aliasPitchScale = milesGlob.channelInfo[channelIndex].aliasPitchScale;
    sampleVolume = AIL_3D_sample_volume(sample);
    if (milesGlob.effectVolume != MSS_SILENT_VOLUME) {
        savedState.logicalVolume =
            sampleVolume / milesGlob.effectVolume;
    } else {
        savedState.logicalVolume = milesGlob.channelInfo[channelIndex].logicalVolume;
    }
    AIL_3D_position(sample,
                    &savedState.position[0],
                    &savedState.position[1],
                    &savedState.position[2]);

    offset = MSS_Write(buffer, offset, bufferSize,
                       &primaryAliasIndex, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_Write(buffer, offset, bufferSize,
                       &secondaryAliasIndex, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_SaveChanInfo(buffer, offset, bufferSize, &milesGlob.channelInfo[channelIndex]);
    return MSS_Write(buffer, offset, bufferSize,
                     &savedState, sizeof(savedState));
}

/* Source: CoDUOMP.exe 0x00455b50..0x00455d46.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_Restore3DChannel. The caller has already consumed the primary alias
 * index; this routine begins by reading the secondary index. Invalid or
 * obsolete alias pairs consume their complete record but do not restart a
 * channel. */
int32_t MSS_Restore3DChannel(const uint8_t *buffer, int32_t offset,
                             int32_t bufferSize,
                             int32_t primaryAliasIndex)
{
    int32_t secondaryAliasIndex = 0;
    mss_channel_info_t savedChannel;
    mss_3d_channel_save_t savedState;
    snd_alias_t *primaryAlias;
    snd_alias_t *secondaryAlias;
    int32_t channelIndex;

    offset = MSS_Read(buffer, offset, bufferSize,
                      &secondaryAliasIndex,
                      MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_RestoreChanInfo(
        buffer, offset, bufferSize, &savedChannel);
    offset = MSS_Read(buffer, offset, bufferSize,
                      &savedState, sizeof(savedState));

    primaryAlias = Com_GetSoundAlias(primaryAliasIndex, SND_ALIAS_BANK_CGAME);
    secondaryAlias = Com_GetSoundAlias(secondaryAliasIndex, SND_ALIAS_BANK_CGAME);
    /* One shared return of the final offset (0x00455d3a): retail keeps that
     * offset in a frame local and packs channelIndex into a dead argument
     * slot. */
    if (primaryAlias != NULL && secondaryAlias != NULL &&
        primaryAlias->type == SND_ALIAS_TYPE_LOADED &&
        secondaryAlias->type == SND_ALIAS_TYPE_LOADED &&
        primaryAlias->soundFileInfo != NULL &&
        secondaryAlias->soundFileInfo == primaryAlias->soundFileInfo &&
        MSS_ValidateSoundAliasBlend(
            primaryAlias, secondaryAlias, qfalse)) {
        /* Retail does not preset channelIndex; the starter always stores it
         * (0x00455cfb). */
        (void)MSS_StartAlias3DSample(
            primaryAlias, savedState.position, &channelIndex,
            secondaryAlias, savedChannel.aliasBlend,
            savedChannel.effectId, savedState.logicalVolume,
            savedState.aliasPitchScale,
            0, savedState.startFraction);
        if (channelIndex >= 0) {
            VectorCopy(savedChannel.effectOffset,
                       milesGlob.channelInfo[channelIndex].effectOffset);
        }
    }
    return offset;
}

/* Source: CoDUOMP.exe 0x00455d50..0x00455f17.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_Save2DChannel. The saved volume is normalized against the global
 * effect volume so restore can reapply the actual Miles gain independently
 * of later channel-volume changes. */
int32_t MSS_Save2DChannel(uint8_t *buffer, int32_t offset,
                          int32_t bufferSize, int32_t channelIndex)
{
    HSAMPLE sample;
    int32_t primaryAliasIndex;
    int32_t secondaryAliasIndex;
    int32_t totalMsec;
    int32_t currentMsec;
    int32_t playbackRate;
    mss_2d_channel_save_t savedState;

    if (MSS_Is2DChannelFree(channelIndex))
        return offset;

    sample = milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST];
    primaryAliasIndex =
        Com_SoundAliasIndex(milesGlob.channelInfo[channelIndex].alias, SND_ALIAS_BANK_CGAME);
    if (primaryAliasIndex == 0)
        return offset;
    secondaryAliasIndex =
        Com_SoundAliasIndex(milesGlob.channelInfo[channelIndex].secondaryAlias, SND_ALIAS_BANK_CGAME);
    if (secondaryAliasIndex == 0)
        return offset;

    AIL_sample_ms_position(sample, &totalMsec, &currentMsec);
    playbackRate = AIL_sample_playback_rate(sample);
    if (totalMsec == 0 || playbackRate == 0)
        return offset;

    savedState.startFraction = (float)(uint32_t)currentMsec / (uint32_t)totalMsec;
    savedState.aliasPitchScale = milesGlob.channelInfo[channelIndex].aliasPitchScale;
    AIL_sample_volume_pan(
        sample, &savedState.logicalVolume, &savedState.pan);
    if (milesGlob.effectVolume != MSS_SILENT_VOLUME) {
        savedState.logicalVolume /= milesGlob.effectVolume;
    } else {
        savedState.logicalVolume = milesGlob.channelInfo[channelIndex].logicalVolume;
    }

    offset = MSS_Write(buffer, offset, bufferSize,
                       &primaryAliasIndex, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_Write(buffer, offset, bufferSize,
                       &secondaryAliasIndex, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_SaveChanInfo(buffer, offset, bufferSize, &milesGlob.channelInfo[channelIndex]);
    return MSS_Write(buffer, offset, bufferSize,
                     &savedState, sizeof(savedState));
}

/* Source: CoDUOMP.exe 0x00455f20..0x0045610a.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_Restore2DChannel. The primary alias index was consumed by the caller.
 * The original consumes but does not use the saved secondary index, then
 * resolves the primary index for both blend endpoints; that asymmetry with
 * the 3D and stream restorers is preserved here. */
int32_t MSS_Restore2DChannel(const uint8_t *buffer, int32_t offset,
                             int32_t bufferSize,
                             int32_t primaryAliasIndex)
{
    int32_t discardedSecondaryAliasIndex = 0;
    mss_channel_info_t savedChannel;
    mss_2d_channel_save_t savedState;
    snd_alias_t *primaryAlias;
    snd_alias_t *secondaryAlias;
    int32_t channelIndex;

    offset = MSS_Read(buffer, offset, bufferSize,
                      &discardedSecondaryAliasIndex,
                      MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_RestoreChanInfo(
        buffer, offset, bufferSize, &savedChannel);
    offset = MSS_Read(buffer, offset, bufferSize,
                      &savedState, sizeof(savedState));

    primaryAlias = Com_GetSoundAlias(primaryAliasIndex, SND_ALIAS_BANK_CGAME);
    secondaryAlias = Com_GetSoundAlias(primaryAliasIndex, SND_ALIAS_BANK_CGAME);
    /* One shared return of the final offset, as in MSS_Restore3DChannel. */
    if (primaryAlias != NULL && secondaryAlias != NULL &&
        primaryAlias->type == SND_ALIAS_TYPE_LOADED &&
        secondaryAlias->type == SND_ALIAS_TYPE_LOADED &&
        primaryAlias->soundFileInfo != NULL &&
        secondaryAlias->soundFileInfo == primaryAlias->soundFileInfo &&
        MSS_ValidateSoundAliasBlend(
            primaryAlias, secondaryAlias, qfalse)) {
        /* Retail does not preset channelIndex; the starter always stores it. */
        (void)MSS_StartAlias2DSample(
            primaryAlias, &channelIndex, secondaryAlias,
            savedChannel.aliasBlend, savedChannel.effectId,
            savedState.logicalVolume, savedState.aliasPitchScale,
            0, savedState.startFraction);
        if (channelIndex >= 0) {
            HSAMPLE const sample =
                milesGlob.sampleHandles2D[
                    channelIndex - MSS_2D_CHANNEL_FIRST];
            AIL_set_sample_volume_pan(
                sample, milesGlob.effectVolume * savedState.logicalVolume,
                savedState.pan);
            VectorCopy(savedChannel.effectOffset,
                       milesGlob.channelInfo[channelIndex].effectOffset);
        }
    }
    return offset;
}

/* Source: CoDUOMP.exe 0x00456110..0x0045632c.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_SaveStreamChannel. The two ambient background slots are intentionally
 * omitted. Other reserved background slots write a zero alias marker when
 * empty, while empty replaceable alias-stream slots contribute no record. */
int32_t MSS_SaveStreamChannel(uint8_t *buffer, int32_t offset,
                              int32_t bufferSize,
                              int32_t channelIndex)
{
    const mss_stream_channel_t *streamChannel;
    HSTREAM stream;
    int32_t primaryAliasIndex;
    int32_t secondaryAliasIndex;
    int32_t totalMsec;
    int32_t currentMsec;
    mss_stream_channel_save_t savedState;
    int32_t playbackRate;

    /* Retail 0x0045611b lays out the replaceable-slot test first. */
    if (channelIndex >= MSS_ALIAS_STREAM_CHANNEL_FIRST) {
        if (MSS_IsStreamChannelFree(channelIndex))
            return offset;
    } else {
        if (channelIndex ==
                MSS_STREAM_CHANNEL_FIRST +
                    MSS_AMBIENT_BACKGROUND_FIRST_INDEX ||
            channelIndex ==
                MSS_STREAM_CHANNEL_FIRST +
                    MSS_AMBIENT_BACKGROUND_SECOND_INDEX) {
            return offset;
        }
        /* The empty marker is written from primaryAliasIndex's own home
         * (retail 0x0045615b and 0x004562c9 share [esp+0x10]; Mac 64(r1)). */
        if (MSS_IsStreamChannelFree(channelIndex)) {
            primaryAliasIndex = 0;
            return MSS_Write(buffer, offset, bufferSize,
                             &primaryAliasIndex,
                             MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
        }
    }

    /* No stream index local: both arrays fold channelIndex - 32 into their
     * displacements (0x00456171, 0x0045621e). */
    stream = milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST];
    primaryAliasIndex =
        Com_SoundAliasIndex(milesGlob.channelInfo[channelIndex].alias, SND_ALIAS_BANK_CGAME);
    if (primaryAliasIndex == 0)
        return offset;
    secondaryAliasIndex =
        Com_SoundAliasIndex(milesGlob.channelInfo[channelIndex].secondaryAlias, SND_ALIAS_BANK_CGAME);
    if (secondaryAliasIndex == 0)
        return offset;

    AIL_stream_ms_position(stream, &totalMsec, &currentMsec);
    if (totalMsec == 0)
        return offset;
    /* Retail and Mac (0x2ef80) form the stream-channel pointer here. */
    streamChannel = &milesGlob.streamChannels[channelIndex - MSS_STREAM_CHANNEL_FIRST];

    savedState.startFraction = (float)(uint32_t)currentMsec / (uint32_t)totalMsec;
    playbackRate = AIL_stream_playback_rate(stream);
    savedState.basePlaybackRate = FastRound(playbackRate / milesGlob.playbackRateScale);
    savedState.logicalVolume = milesGlob.channelInfo[channelIndex].logicalVolume;
    AIL_stream_volume_pan(
        stream, &savedState.relativeVolume, &savedState.pan);
    /* Retail falls through to the division (0x00456298). */
    if (milesGlob.effectVolume != MSS_SILENT_VOLUME) {
        savedState.relativeVolume /= milesGlob.effectVolume;
    } else {
        savedState.relativeVolume = milesGlob.channelInfo[channelIndex].logicalVolume;
    }
    VectorCopy(streamChannel->position, savedState.position);

    offset = MSS_Write(buffer, offset, bufferSize,
                       &primaryAliasIndex, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_Write(buffer, offset, bufferSize,
                       &secondaryAliasIndex, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_SaveChanInfo(buffer, offset, bufferSize, &milesGlob.channelInfo[channelIndex]);
    return MSS_Write(buffer, offset, bufferSize,
                     &savedState, sizeof(savedState));
}

/* Source: CoDUOMP.exe 0x00456330..0x00456586.
 * Name and source-level call structure: exact same-module Mac symbol
 * MSS_RestoreStreamChannel. As in MSS_Restore2DChannel, the secondary alias
 * index is consumed but the primary alias is resolved for both endpoints. */
int32_t MSS_RestoreStreamChannel(const uint8_t *buffer,
                                 int32_t offset, int32_t bufferSize,
                                 int32_t primaryAliasIndex,
                                 int32_t channelIndex)
{
    int32_t discardedSecondaryAliasIndex = 0;
    mss_channel_info_t savedChannel;
    mss_stream_channel_save_t savedState;
    snd_alias_t *primaryAlias;
    snd_alias_t *secondaryAlias;
    int32_t durationMsec;

    offset = MSS_Read(buffer, offset, bufferSize,
                      &discardedSecondaryAliasIndex,
                      MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
    offset = MSS_RestoreChanInfo(
        buffer, offset, bufferSize, &savedChannel);
    offset = MSS_Read(buffer, offset, bufferSize,
                      &savedState, sizeof(savedState));

    primaryAlias = Com_GetSoundAlias(primaryAliasIndex, SND_ALIAS_BANK_CGAME);
    secondaryAlias = Com_GetSoundAlias(primaryAliasIndex, SND_ALIAS_BANK_CGAME);
    /* One shared return of the final offset (0x0045657a), as in
     * MSS_Restore3DChannel. */
    if (primaryAlias != NULL && secondaryAlias != NULL &&
        primaryAlias->type == SND_ALIAS_TYPE_STREAMED &&
        secondaryAlias->type == SND_ALIAS_TYPE_STREAMED &&
        MSS_ValidateSoundAliasBlend(
            primaryAlias, secondaryAlias, qfalse)) {
        /* A negative requested channel is replaced in place by the channel
         * MSS_StartAliasStream allocates; retail reuses the argument slot
         * (0x004564aa). */
        if (channelIndex < 0) {
            durationMsec = MSS_StartAliasStream(primaryAlias, secondaryAlias, savedChannel.aliasBlend, savedChannel.effectId, savedState.position, savedState.logicalVolume, MSS_FULL_VOLUME, 0, savedState.startFraction, &channelIndex);
        } else {
            durationMsec = MSS_StartAliasStreamOnChannel(
                primaryAlias, secondaryAlias, savedChannel.aliasBlend,
                savedChannel.effectId, savedState.position,
                savedState.logicalVolume, MSS_FULL_VOLUME, 0,
                savedState.startFraction, channelIndex);
        }

        if (channelIndex >= 0) {
            const int32_t streamIndex =
                channelIndex - MSS_STREAM_CHANNEL_FIRST;
            HSTREAM const stream =
                milesGlob.streamHandles[streamIndex];
            const int32_t elapsedMsec = FastRound((float)(
                durationMsec *
                savedState.startFraction));
            milesGlob.channelInfo[channelIndex].endTime -= elapsedMsec;
            AIL_set_stream_volume_pan(
                stream, milesGlob.effectVolume * savedState.relativeVolume,
                savedState.pan);
            AIL_set_stream_playback_rate(
                stream, FastRound((float)(
                    savedState.basePlaybackRate *
                    milesGlob.channelInfo[channelIndex].aliasPitchScale *
                    milesGlob.playbackRateScale)));
            /* Retail stores the three components directly (0x00456568). */
            VectorCopy(savedChannel.effectOffset,
                       milesGlob.channelInfo[channelIndex].effectOffset);
        }
    }
    return offset;
}

/* Source: CoDUOMP.exe 0x00456590..0x004567c3.
 * Name and source-level loop structure: exact same-module Mac symbol
 * MSS_Save. The outer format contains the cgame alias checksum, channel
 * volume/fade state, then zero-terminated 3D, 2D, and stream channel lists. */
int32_t MSS_Save(uint8_t *saveData, int32_t saveCapacity)
{
    int32_t offset = 0;
    const int32_t aliasChecksum =
        Com_SoundAliasChecksum(SND_ALIAS_BANK_CGAME);
    int32_t listTerminator = 0;

    offset = MSS_Write(saveData, offset, saveCapacity,
                       &aliasChecksum, sizeof(aliasChecksum));
    offset = MSS_Write(saveData, offset, saveCapacity,
                       milesGlob.channelVolumes,
                       sizeof(milesGlob.channelVolumes));

    offset = MSS_Write(saveData, offset, saveCapacity,
                       &milesGlob.environment, sizeof(milesGlob.environment));
    offset = MSS_Write(saveData, offset, saveCapacity,
                       &milesGlob.backgroundFades[0],
                       sizeof(milesGlob.backgroundFades[0]));
    offset = MSS_Write(saveData, offset, saveCapacity,
                       &milesGlob.backgroundFades[3],
                       sizeof(milesGlob.backgroundFades[3]));
    offset = MSS_Write(saveData, offset, saveCapacity,
                       &milesGlob.backgroundFades[4],
                       sizeof(milesGlob.backgroundFades[4]));

    if (milesGlob.digitalDriver != NULL) {
        int32_t channelIndex;

        for (channelIndex = 0;
             channelIndex < milesGlob.max3DChannels; ++channelIndex) {
            offset = MSS_Save3DChannel(
                saveData, offset, saveCapacity, channelIndex);
        }
    }
    offset = MSS_Write(saveData, offset, saveCapacity,
                       &listTerminator, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);

    if (milesGlob.digitalDriver != NULL) {
        int32_t channelIndex;
        for (channelIndex = MSS_2D_CHANNEL_FIRST;
             channelIndex < MSS_2D_CHANNEL_FIRST + milesGlob.channelCount2D; ++channelIndex) {
            offset = MSS_Save2DChannel(
                saveData, offset, saveCapacity, channelIndex);
        }
    }
    offset = MSS_Write(saveData, offset, saveCapacity,
                       &listTerminator, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);

    if (milesGlob.digitalDriver != NULL) {
        int32_t channelIndex;
        for (channelIndex = MSS_STREAM_CHANNEL_FIRST;
             channelIndex < MSS_STREAM_CHANNEL_FIRST + milesGlob.streamChannelCount; ++channelIndex) {
            offset = MSS_SaveStreamChannel(
                saveData, offset, saveCapacity, channelIndex);
        }
    }
    return MSS_Write(saveData, offset, saveCapacity,
                     &listTerminator, MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
}

/* Source: CoDUOMP.exe 0x004567d0..0x00456a7e.
 * Name and source-level loop structure: exact same-module Mac symbol
 * MSS_Restore. A checksum mismatch is nonfatal and leaves the current sound
 * state untouched; malformed/trailing data is a drop error after the whole
 * expected format has been consumed. */
void MSS_Restore(const uint8_t *saveData, int32_t saveSize)
{
    int32_t savedAliasChecksum;
    int32_t offset;
    int32_t primaryAliasIndex;
    int32_t backgroundIndex;

    if (milesGlob.digitalDriver == NULL)
        return;

    offset = MSS_Read(
        saveData, 0, saveSize,
        &savedAliasChecksum, sizeof(savedAliasChecksum));
    if (savedAliasChecksum !=
        Com_SoundAliasChecksum(SND_ALIAS_BANK_CGAME)) {
        Com_Printf(
            "^3Couldn't restore sound state: sound aliases have changed "
            "since saving.\n");
        return;
    }

    offset = MSS_Read(saveData, offset, saveSize,
                      milesGlob.channelVolumes,
                      sizeof(milesGlob.channelVolumes));
    offset = MSS_Read(saveData, offset, saveSize,
                      &milesGlob.environment, sizeof(milesGlob.environment));
    AIL_set_digital_master_room_type(milesGlob.digitalDriver, milesGlob.environment.roomType);
    AIL_set_3D_room_type(milesGlob.provider3D, milesGlob.environment.roomType);

    offset = MSS_Read(saveData, offset, saveSize,
                      &milesGlob.backgroundFades[0],
                      sizeof(milesGlob.backgroundFades[0]));
    offset = MSS_Read(saveData, offset, saveSize,
                      &milesGlob.backgroundFades[3],
                      sizeof(milesGlob.backgroundFades[3]));
    offset = MSS_Read(saveData, offset, saveSize,
                      &milesGlob.backgroundFades[4],
                      sizeof(milesGlob.backgroundFades[4]));

    for (;;) {
        primaryAliasIndex = 0;
        offset = MSS_Read(saveData, offset, saveSize,
                          &primaryAliasIndex,
                          MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
        if (primaryAliasIndex == 0)
            break;
        offset = MSS_Restore3DChannel(
            saveData, offset, saveSize, primaryAliasIndex);
    }

    for (;;) {
        primaryAliasIndex = 0;
        offset = MSS_Read(saveData, offset, saveSize,
                          &primaryAliasIndex,
                          MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
        if (primaryAliasIndex == 0)
            break;
        offset = MSS_Restore2DChannel(
            saveData, offset, saveSize, primaryAliasIndex);
    }

    for (backgroundIndex = 0;
         backgroundIndex < MSS_ALIAS_STREAM_SLOT_FIRST;
         ++backgroundIndex) {
        if (backgroundIndex == MSS_AMBIENT_BACKGROUND_FIRST_INDEX ||
            backgroundIndex == MSS_AMBIENT_BACKGROUND_SECOND_INDEX) {
            continue;
        }
        primaryAliasIndex = 0;
        offset = MSS_Read(saveData, offset, saveSize,
                          &primaryAliasIndex,
                          MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
        if (primaryAliasIndex != 0) {
            offset = MSS_RestoreStreamChannel(
                saveData, offset, saveSize, primaryAliasIndex,
                MSS_STREAM_CHANNEL_FIRST + backgroundIndex);
        }
    }

    for (;;) {
        primaryAliasIndex = 0;
        offset = MSS_Read(saveData, offset, saveSize,
                          &primaryAliasIndex,
                          MSS_SAVED_ALIAS_INDEX_BYTE_COUNT);
        if (primaryAliasIndex == 0)
            break;
        offset = MSS_RestoreStreamChannel(
            saveData, offset, saveSize, primaryAliasIndex, -1);
    }

    if (offset != saveSize) {
        Com_Error(
            ERR_DROP,
            "\x15" "sound state buffer size too big; probably due to an "
            "old or corrupt savegame\n");
    }
}

/* Source: CoDUOMP.exe 0x00456a80..0x00456ad7. Windows-only role name: MSS_QueueRestore. This entry
 * owns a private pending copy because the actual restore is deferred until
 * MSS_Update reaches an unpaused frame. Music and ambient streams survive
 * while the other active sounds are stopped immediately. */
void MSS_QueueRestore(const uint8_t *saveData, int32_t saveSize)
{
    MSS_StopSounds(
        MSS_STOP_PRESERVE_MUSIC | MSS_STOP_PRESERVE_AMBIENT);
    if (milesGlob.restoreBuffer != NULL)
        Z_FreeInternal(milesGlob.restoreBuffer);

    milesGlob.restoreSize = saveSize;
    milesGlob.restoreBuffer = Z_MallocInternal(saveSize);
    Com_Memcpy(milesGlob.restoreBuffer, saveData, saveSize);
}

/* Source: CoDUOMP.exe 0x00456ae0..0x00456bde.
 * Name and source-level loop structure: exact same-module Mac symbol
 * MSS_GetSoundOverlay2D. Free slots clear only soundFile; callers own the
 * remaining fields of unused records. */
int32_t MSS_GetSoundOverlay2D(mss_sound_overlay_t *overlay,
                              int32_t maxCount)
{
    int32_t index;

    if (maxCount > milesGlob.channelCount2D)
        maxCount = milesGlob.channelCount2D;

    for (index = 0; index < maxCount; ++index) {
        const int32_t channelIndex = MSS_2D_CHANNEL_FIRST + index;
        mss_sound_overlay_t *const entry = &overlay[index];
        HSAMPLE sample;
        int32_t playbackRate;
        if (MSS_Is2DChannelFree(channelIndex)) {
            entry->soundFile = NULL;
            continue;
        }

        entry->soundFile = milesGlob.channelInfo[channelIndex].alias->soundFile;
        sample = milesGlob.sampleHandles2D[channelIndex - MSS_2D_CHANNEL_FIRST];
        playbackRate = AIL_sample_playback_rate(sample);
        if (playbackRate == 0)
            playbackRate = milesGlob.channelInfo[channelIndex].basePlaybackRate;
        entry->logicalVolume =
            milesGlob.channelInfo[channelIndex].logicalVolume * MSS_OVERLAY_VOLUME_SCALE;
        AIL_sample_volume_pan(sample, &entry->relativeVolume, NULL);
        entry->relativeVolume *= MSS_OVERLAY_VOLUME_SCALE;
        if (milesGlob.effectVolume != MSS_SILENT_VOLUME)
            entry->relativeVolume /= milesGlob.effectVolume;
        entry->basePlaybackRate = milesGlob.channelInfo[channelIndex].basePlaybackRate;
        entry->pitchScale = (float)playbackRate / entry->basePlaybackRate;
    }
    return maxCount;
}

#pragma optimize("p", on)
int32_t MSS_GetSoundOverlay3D(mss_sound_overlay_t *overlay,
                              int32_t maxCount)
{
    int32_t channelIndex;

    if (maxCount > milesGlob.max3DChannels)
        maxCount = milesGlob.max3DChannels;

    for (channelIndex = 0;
         channelIndex < maxCount; ++channelIndex) {
        H3DSAMPLE sample;
        int32_t playbackRate;
        vec3_t unusedPosition;
        float playbackRateFloat;
        float relativeVolume;
        float basePlaybackRateFloat;
        if (MSS_Is3DChannelFree(channelIndex)) {
            overlay[channelIndex].soundFile = NULL;
            continue;
        }

        overlay[channelIndex].soundFile = milesGlob.channelInfo[channelIndex].alias->soundFile;
        sample = milesGlob.sampleHandles3D[channelIndex];
        (void)AIL_3D_sample_length(sample);
        playbackRate = AIL_3D_sample_playback_rate(sample);
        if (playbackRate == 0)
            playbackRate = milesGlob.channelInfo[channelIndex].basePlaybackRate;
        AIL_3D_position(sample, &unusedPosition[0],
                        &unusedPosition[1], &unusedPosition[2]);
        overlay[channelIndex].logicalVolume =
            milesGlob.channelInfo[channelIndex].logicalVolume * MSS_OVERLAY_VOLUME_SCALE;
        relativeVolume =
            AIL_3D_sample_volume(sample) * MSS_OVERLAY_VOLUME_SCALE;
        overlay[channelIndex].relativeVolume = relativeVolume;
        if (milesGlob.effectVolume != MSS_SILENT_VOLUME)
            overlay[channelIndex].relativeVolume = relativeVolume / milesGlob.effectVolume;
        overlay[channelIndex].basePlaybackRate = milesGlob.channelInfo[channelIndex].basePlaybackRate;
        /* Unlike the 2D and stream bodies, this path stores both integer
         * conversions as binary32 before reloading them for the divide. */
        playbackRateFloat = (float)playbackRate;
        basePlaybackRateFloat = (float)overlay[channelIndex].basePlaybackRate;
        overlay[channelIndex].pitchScale = playbackRateFloat / basePlaybackRateFloat;
    }
    return maxCount;
}
#pragma optimize("", on)

/* Source: CoDUOMP.exe 0x00456d10..0x00456e0f.
 * Name and source-level loop structure: exact same-module Mac symbol
 * MSS_GetSoundOverlayStream. MSS_IsStreamChannelFree also performs the
 * original close-and-clear of streams whose Miles status is done. */
int32_t MSS_GetSoundOverlayStream(mss_sound_overlay_t *overlay,
                                  int32_t maxCount)
{
    int32_t index;

    if (maxCount > milesGlob.streamChannelCount)
        maxCount = milesGlob.streamChannelCount;

    for (index = 0; index < maxCount; ++index) {
        const int32_t channelIndex = MSS_STREAM_CHANNEL_FIRST + index;
        mss_sound_overlay_t *const entry = &overlay[index];
        HSTREAM stream;
        int32_t playbackRate;
        if (MSS_IsStreamChannelFree(channelIndex)) {
            entry->soundFile = NULL;
            continue;
        }

        entry->soundFile = milesGlob.channelInfo[channelIndex].alias->soundFile;
        stream = milesGlob.streamHandles[channelIndex - MSS_STREAM_CHANNEL_FIRST];
        playbackRate = AIL_stream_playback_rate(stream);
        entry->logicalVolume =
            milesGlob.channelInfo[channelIndex].logicalVolume * MSS_OVERLAY_VOLUME_SCALE;
        AIL_stream_volume_pan(stream, &entry->relativeVolume, NULL);
        entry->relativeVolume *= MSS_OVERLAY_VOLUME_SCALE;
        if (milesGlob.effectVolume != MSS_SILENT_VOLUME)
            entry->relativeVolume /= milesGlob.effectVolume;
        entry->basePlaybackRate = milesGlob.channelInfo[channelIndex].basePlaybackRate;
        entry->pitchScale = (float)playbackRate / entry->basePlaybackRate;
    }
    return maxCount;
}

/* Source: CoDUOMP.exe 0x00456e10..0x00456e56.
 * Name and dispatch values: exact same-module Mac symbol
 * MSS_GetSoundOverlay. */
int32_t MSS_GetSoundOverlay(mssSoundOverlayType_t overlayType,
                            mss_sound_overlay_t *overlay,
                            int32_t maxCount, int32_t *cpuPercent)
{
    if (milesGlob.digitalDriver == NULL)
        return 0;
    if (cpuPercent != NULL)
        *cpuPercent = milesGlob.cpuPercent;

    switch (overlayType) {
    case MSS_SOUND_OVERLAY_3D:
        return MSS_GetSoundOverlay3D(overlay, maxCount);
    case MSS_SOUND_OVERLAY_STREAM:
        return MSS_GetSoundOverlayStream(overlay, maxCount);
    case MSS_SOUND_OVERLAY_2D:
        return MSS_GetSoundOverlay2D(overlay, maxCount);
    default:
        return 0;
    }
}

/* Source: CoDUOMP.exe 0x00456e60..0x00456f41.
 * Name: exact same-module Mac symbol InitEAXManager. The Mac implementation
 * is a stub because EAXMan is Windows-only; this shared body reaches the same
 * disabled state whenever the selected sound provider does not expose EAX.
 * The Windows body dynamically loads EAXMan.dll and resolves its one factory
 * rather than making EAXMan a required link dependency. */
void InitEAXManager(void)
{
    eax_manager_create_t createManager;
    const char *mapName;

    mss_eaxEnvironmentSet = qfalse;

    if (mss_eaxSupported) {
        mss_eaxLib = LoadLibraryA("EAXMan.dll");
        if (mss_eaxLib != NULL) {
            createManager = (eax_manager_create_t)GetProcAddress(mss_eaxLib, "EaxManagerCreate");
            if (createManager != NULL &&
                createManager(&mss_eaxObject) == MSS_EAX_RESULT_OK) {
                mapName = Cvar_VariableString("mapname");
                if (strcmp(mss_eaxMapName, mapName) != 0) {
                    EALFileInit(mapName);
                    strcpy(mss_eaxMapName, mapName);
                }
                return;
            }
        }
    }

    if (mss_eaxLib != NULL) {
        FreeLibrary(mss_eaxLib);
        mss_eaxLib = NULL;
    }
    mss_eaxObject = NULL;
    mss_eaxSupported = qfalse;
}

/* Source: CoDUOMP.exe 0x00456f50..0x00456fd1.
 * Name: exact same-module Mac symbol ReleaseEAXManager. The two EAXMan calls
 * use the external object's stdcall vtable; the Mac symbol is an empty stub. */
void ReleaseEAXManager(void)
{
    int32_t dryRoomLevel;

    mss_eaxSupported = qfalse;
    mss_eaxMapName[0] = '\0';
    mss_eaxRoomId = MSS_EAX_ROOM_ID_INVALID;

    if (mss_eaxEnvironmentSet) {
        (void)mss_eaxObject->vtable->clearEnvironment(
            mss_eaxObject, MSS_EAX_ENVIRONMENT_NONE);
        mss_eaxEnvironmentSet = qfalse;
    }

    dryRoomLevel = MSS_EAX_DRY_ROOM_LEVEL;
    (void)AIL_set_3D_provider_preference(
        milesGlob.provider3D, "EAX2 room", &dryRoomLevel);

    if (mss_eaxObject != NULL) {
        (void)mss_eaxObject->vtable->release(mss_eaxObject);
        mss_eaxObject = NULL;
    }
    if (mss_eaxLib != NULL) {
        FreeLibrary(mss_eaxLib);
        mss_eaxLib = NULL;
    }
}

/* Source: CoDUOMP.exe 0x00456fe0..0x00457092.
 * Name and source-level call structure: exact same-module Mac symbol
 * EALFileInit. MSVC inlines StripExtension and UnloadEALFile here. The two
 * adjacent 64-byte stack objects and the unbounded sprintf call are proven by
 * the Windows stack offsets. */
void EALFileInit(const char *mapName)
{
    char strippedMapName[MAX_QPATH];
    char ealPath[MAX_QPATH];

    if (mss_eaxEnvironmentSet)
        UnloadEALFile();

    StripExtension(mapName, strippedMapName);
    sprintf(ealPath, "eagle/%s.eal", strippedMapName);

    mss_eaxEnvironmentSet = LoadEALFile(ealPath);
    if (!mss_eaxEnvironmentSet) {
        int32_t dryRoomLevel = MSS_EAX_DRY_ROOM_LEVEL;
        (void)AIL_set_3D_provider_preference(
            milesGlob.provider3D, "EAX2 room", &dryRoomLevel);
    }
}

/* Source: CoDUOMP.exe 0x004570a0..0x00457144.
 * Name: exact same-module Mac symbol LoadEALFile (a stub there because EAX is
 * Windows-only). The Windows EAXMan method accepts either an engine-loaded
 * memory image (source type 2) or a filesystem path (source type 0). The
 * original uses different success tests for those two API modes: exactly zero
 * for memory, any nonnegative HRESULT for a path. */
qboolean LoadEALFile(const char *path)
{
    void *fileData = NULL;
    int32_t fileLength;
    int32_t result;
    qboolean loaded = qfalse;

    if (mss_eaxObject == NULL || !mss_eaxSupported)
        return qfalse;
    if (strstr(path, "nomap") != NULL)
        return qfalse;

    mss_eaxRoomId = MSS_EAX_ROOM_ID_INVALID;
    fileLength = FS_ReadFile(path, &fileData);
    if (fileData != NULL && fileLength != MSS_EAL_FILE_READ_FAILED) {
        result = mss_eaxObject->vtable->loadEnvironment(
            mss_eaxObject, fileData, MSS_EAL_SOURCE_MEMORY);
        FS_FreeFile(fileData);
        if (result == MSS_EAX_RESULT_OK)
            loaded = qtrue;
    } else if (mss_eaxObject->vtable->loadEnvironment(mss_eaxObject, path, MSS_EAL_SOURCE_PATH) >= MSS_EAX_RESULT_OK) {
        loaded = qtrue;
    }
    return loaded;
}

/* Source: CoDUOMP.exe 0x00457150..0x00457171. Name and behavior: exact
 * same-module Mac symbol UnloadEALFile. */
void UnloadEALFile(void)
{
    if (!mss_eaxEnvironmentSet)
        return;

    (void)mss_eaxObject->vtable->clearEnvironment(
        mss_eaxObject, MSS_EAX_ENVIRONMENT_NONE);
    mss_eaxEnvironmentSet = qfalse;
}

/* Source: CoDUOMP.exe 0x00457180..0x0045722d.
 * Name: exact same-module Mac symbol UpdateEAXListener (a platform stub in
 * that build). EAXMan uses x,z,y coordinates. A newly selected environment is
 * pushed to Miles only when it differs from mss_eaxRoomId; the room id is not
 * cached when either EAXMan query or the listener-application gate fails. */
void UpdateEAXListener(const vec3_t origin)
{
    vec3_t eaxPosition;
    int32_t environmentId;
    eax_listener_properties_t properties;

    if (!mss_eaxEnvironmentSet || mss_underwaterEffectActive)
        return;

    eaxPosition[0] = origin[0];
    eaxPosition[1] = origin[2];
    eaxPosition[2] = origin[1];
    if (mss_eaxObject->vtable->queryListener(
            mss_eaxObject, MSS_EAX_LISTENER_ID, eaxPosition,
            &environmentId, qtrue) < MSS_EAX_RESULT_OK) {
        return;
    }
    if (environmentId == mss_eaxRoomId || !mss_eaxApplyListener)
        return;

    if (mss_eaxObject->vtable->getEnvironment(
            mss_eaxObject, environmentId,
            &properties) < MSS_EAX_RESULT_OK) {
        return;
    }

    properties.airAbsorptionHF = 0.0f;
    (void)AIL_set_3D_provider_preference(
        milesGlob.provider3D, "EAX all parameters", &properties);
    mss_eaxRoomId = environmentId;
}

/* Source: CoDUOMP.exe 0x00457230..0x00457300.
 * Name: exact same-module Mac symbol UpdateEAXBuffer (a platform stub there).
 * The Windows caller carries the Miles sample in EDI and the world position in
 * EAX; both are real source inputs. The previous one-argument prototype lost
 * that sample dependency. EAXMan again consumes x,z,y coordinates and returns
 * the five Miles EAX2 sample preferences used below. */
void UpdateEAXBuffer(H3DSAMPLE sample,
                     const vec3_t position)
{
    int32_t obstruction;
    float obstructionLFRatio;
    vec3_t eaxPosition;
    eax_source_query_workspace_t workspace;

    if (!mss_eaxEnvironmentSet || mss_underwaterEffectActive)
        return;

    workspace.scale = 1.0f;
    eaxPosition[0] = position[0];
    eaxPosition[1] = position[2];
    eaxPosition[2] = position[1];

    if (mss_eaxObject->vtable->querySource(
            mss_eaxObject, MSS_EAX_SOURCE_ID, eaxPosition,
            &obstruction, &obstructionLFRatio,
            &workspace.occlusion, &workspace.occlusionLFRatio, &workspace.occlusionRoomRatio,
            &workspace, qfalse) != MSS_EAX_RESULT_OK) {
        return;
    }

    if (mss_eaxApplyObstruction) {
        AIL_set_3D_sample_preference(sample, "EAX2 sample obstruction", &obstruction);
        AIL_set_3D_sample_preference(sample, "EAX2 sample obstruction LF ratio", &obstructionLFRatio);
    }
    if (mss_eaxApplyOcclusion) {
        AIL_set_3D_sample_preference(sample, "EAX2 sample occlusion", &workspace.occlusion);
        AIL_set_3D_sample_preference(sample, "EAX2 sample occlusion LF ratio", &workspace.occlusionLFRatio);
        AIL_set_3D_sample_preference(sample, "EAX2 sample occlusion room ratio", &workspace.occlusionRoomRatio);
    }
}
