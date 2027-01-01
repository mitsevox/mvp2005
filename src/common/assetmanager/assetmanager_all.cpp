// assetmanager_all.cpp: the asset manager's folder as EA built it, one object. The name is ours.
// assetmanager.cpp is the one .cpp file that the binary names; the rest is not split into its files yet.
#include "common/assetmanager/assetmanager.cpp"
#include "common/ai/physics/collider.h"
#include "common/ai/player/bodypart.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/feitemlist.h"
#include "common/frontend/feutil.h"
#include "common/geomlib/geomlib.h"
#include "common/debug/debugsettings.h"

// The place of a foul pole that the ballpark does not have.
const float kNoFoulPole = 999999.0f;

// The archives that are held in memory, by what is in them. The numbers that ResolveResourceArchive
// knows them by are in the same order.
void* gStartupArchive = 0;
void* gPurgeArchive = 0;
void* gDatabaseArchive = 0;
void* gScheduleArchive = 0;
void* gProgressArchive = 0;
void* gRookieArchive = 0;
void* gStadiumArchive = 0;
void* gUnloadedArchive = 0; // Nothing loads it.
char* gFrontendMiscArchive = 0;
void* gCrowdSoundArchive = 0;
void* gSpeechArchive = 0;
void* gTemporaryArchive = 0;

// The startup archive is needed only while the nested archive is read.
void LoadStartupArchiveBuffer()
{
    if (ResourceFileExists("initstaz.big", 0)) {
        HANDLE_def* archive = 0;
        FILESYS_addbigsync("initstaz.big", 0x100, 0, &archive);
        gStartupArchive = LoadPackedResourceFile("initstay.big", 0x400);
        FILESYS_delbigsync(archive, 0);
    } else {
        gStartupArchive = 0;
    }
}

// Release the buffer selected by the startup archive loader.
void ReleaseStartupArchiveBuffer()
{
    if (gStartupArchive) {
        MEM_free(gStartupArchive);
        gStartupArchive = 0;
    }
}

// The purge buffer is kept after its temporary containing archive is closed.
void LoadPurgeArchiveBuffer()
{
    if (ResourceFileExists("initprgz.big", 0)) {
        HANDLE_def* archive = 0;
        FILESYS_addbigsync("initprgz.big", 0x100, 0, &archive);
        gPurgeArchive = LoadPackedResourceFile("initpurge.big", 0x500);
        FILESYS_delbigsync(archive, 0);
    } else {
        gPurgeArchive = 0;
    }
}

// Release the buffer selected by the purge archive loader.
void ReleasePurgeArchiveBuffer()
{
    if (gPurgeArchive) {
        MEM_free(gPurgeArchive);
        gPurgeArchive = 0;
    }
}

// The screen where a player is created calls these two when it opens and closes. They do nothing.
void LoadCreatePlayerBuffer()
{
}

void ReleaseCreatePlayerBuffer()
{
}

// Cache the database archive once its path can be resolved.
void LoadDatabaseBuffer()
{
    if (ResourceFileExists("database\\database.big", 0) == 1)
        gDatabaseArchive = LoadResource("database\\database.big", 0x500, 14, 0);
    else
        gDatabaseArchive = 0;
}

// Discard the buffered database archive.
void ReleaseDatabaseBuffer()
{
    if (gDatabaseArchive) {
        MEM_free(gDatabaseArchive);
        gDatabaseArchive = 0;
    }
}

// Cache the schedule archive once its path can be resolved.
void LoadScheduleBuffer()
{
    if (ResourceFileExists("database\\schedule.big", 0) == 1)
        gScheduleArchive = LoadResource("database\\schedule.big", 0x500, 14, 0);
    else
        gScheduleArchive = 0;
}

// Discard the buffered schedule archive.
void ReleaseScheduleBuffer()
{
    if (gScheduleArchive) {
        MEM_free(gScheduleArchive);
        gScheduleArchive = 0;
    }
}

// Cache the progress archive once its path can be resolved.
void LoadProgressBuffer()
{
    if (ResourceFileExists("database\\progress.big", 0) == 1)
        gProgressArchive = LoadResource("database\\progress.big", 0x500, 14, 0);
    else
        gProgressArchive = 0;
}

// Discard the buffered progress archive.
void ReleaseProgressBuffer()
{
    if (gProgressArchive) {
        MEM_free(gProgressArchive);
        gProgressArchive = 0;
    }
}

// The rookie archive uses the same allocation class as the startup buffer.
void LoadRookieBuffer()
{
    if (ResourceFileExists("database\\rookie.big", 0) == 1)
        gRookieArchive = LoadResource("database\\rookie.big", 0x400, 14, 0);
    else
        gRookieArchive = 0;
}

// Discard the buffered rookie archive.
void ReleaseRookieBuffer()
{
    if (gRookieArchive) {
        MEM_free(gRookieArchive);
        gRookieArchive = 0;
    }
}

// Loads the archive of the ballpark that the game is played in.
void LoadStadiumArchive(const char* path)
{
    if (ResourceFileExists(path, 0))
        gStadiumArchive = LoadResource(path, 0x500, 14, 0);
    else
        gStadiumArchive = 0;
}

// Frees the ballpark's archive.
void ReleaseStadiumArchive()
{
    if (gStadiumArchive) {
        MEM_free(gStadiumArchive);
        gStadiumArchive = 0;
    }
}

// Cache the front-end archive buffer while its resources are active.
void LoadFrontendMiscBuffer()
{
    if (ResourceFileExists("frontend/misc.big", 0))
        gFrontendMiscArchive = (char*)LoadResource("frontend/misc.big", 0x500, 14, 0);
    else
        gFrontendMiscArchive = 0;
}

// This buffer is owned by the front-end resource loader.
void ReleaseFrontendMiscBuffer()
{
    if (gFrontendMiscArchive) {
        ::operator delete(gFrontendMiscArchive);
        gFrontendMiscArchive = 0;
    }
}

// Loads the database of the crowd's sounds.
void LoadCrowdSoundArchive(const char* path)
{
    if (ResourceFileExists(path, 0))
        gCrowdSoundArchive = LoadResource(path, 0x500, 14, 0);
    else
        gCrowdSoundArchive = 0;
}

// Frees the database of the crowd's sounds.
void ReleaseCrowdSoundArchive()
{
    if (gCrowdSoundArchive) {
        MEM_free(gCrowdSoundArchive);
        gCrowdSoundArchive = 0;
    }
}

// Loads the database of the commentary's lines.
void LoadSpeechArchive(const char* path)
{
    if (ResourceFileExists(path, 0))
        gSpeechArchive = LoadResource(path, 0x500, 14, 0);
    else
        gSpeechArchive = 0;
}

// Frees the database of the commentary's lines.
void ReleaseSpeechArchive()
{
    if (gSpeechArchive) {
        MEM_free(gSpeechArchive);
        gSpeechArchive = 0;
    }
}

// Cache the temporary logo archive used by the resource reader.
void LoadTemporaryArchiveBuffer()
{
    if (ResourceFileExists("frontend/logos_a.big", 0))
        gTemporaryArchive = LoadResource("frontend/logos_a.big", 0x100, 14, 0);
    else
        gTemporaryArchive = 0;
}

// Clear the temporary archive allocation after the reader closes it.
void ReleaseTemporaryArchiveBuffer()
{
    MEM_free(gTemporaryArchive);
    gTemporaryArchive = 0;
}

extern "C" void ResetResourceLoadGroup(ResourceArchiveCache* cache, ResourceLoadGroup* group);

// How the contents of an archive are read (our names).
enum eResourceReadMode {
    RESOURCE_READ_NOTHING,  // no archive, or one that is not known
    RESOURCE_READ_IN_PLACE, // used where it is in the archive in memory
    RESOURCE_READ_COPY,     // unpacked or copied out of the archive in memory
    RESOURCE_READ_FILE      // read from its own file
};

extern "C" void ResolveResourceArchive(int archive, void** image, int* mode);
extern "C" void SetResourceReadError(ResourceReadStatus* status, int error);
extern "C" void PollMediaAfterResourceError(const char* path);

extern "C" void* LoadResourceFileWithExtraFlag(const char* path, int* length, int flags);

ResourcePoller* gResourcePoller = 0;
int gUnusedAssetWord2 = 0; // Nothing reads it.

// Reads into the caller's fixed buffer and discards the result after a media error.
extern "C" int ReadResourceFileIntoBuffer(const char* path, void* buffer, int length)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = FILE_loadat(path, buffer, length);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Load a resource and tell its size. A resource in a mounted archive can be used where it is, or is unpacked or
// copied into memory of its own; anything else is read from its own file.
void* LoadResource(const char* path, int memoryClass, int archive, int* length)
{
    void* result = 0;
    int offset = 0;
    int size = 0;
    int fileSize = 0;
    void* image = 0;
    int mode = RESOURCE_READ_NOTHING;
    ReportDebugMessage("Loading %s\n", path);
    ResolveResourceArchive(archive, &image, &mode);
    switch (mode) {
    case RESOURCE_READ_NOTHING:
        break;
    case RESOURCE_READ_IN_PLACE:
        if (image) {
            BIG_locate(image, path, 0, &offset, length);
            result = (char*)image + offset;
        } else {
            result = LoadResourceFileWithExtraFlag(path, &fileSize, memoryClass);
            if (length)
                *length = fileSize;
        }
        break;
    case RESOURCE_READ_COPY:
        if (image) {
            BIG_locate(image, path, 0, &offset, &size);
            result = (char*)image + offset;
            void* buffer;
            int unpackedSize = unpacksizez(result);
            if (unpackedSize) {
                if (length)
                    *length = unpackedSize;
                buffer = MEM_alloc(path, unpackedSize, memoryClass);
                unpack(result, buffer);
            } else {
                if (length)
                    *length = size;
                buffer = MEM_alloc(path, size, memoryClass);
                MEM_copy(buffer, result, size);
            }
            result = buffer;
        } else {
            result = LoadResourceFileWithExtraFlag(path, &fileSize, memoryClass);
            if (length)
                *length = fileSize;
        }
        break;
    case RESOURCE_READ_FILE:
        result = LoadResourceFileWithExtraFlag(path, &fileSize, memoryClass);
        if (result) {
            if (length)
                *length = MEM_size(result);
        } else if (length) {
            *length = 0;
        }
        break;
    }
    if (!result)
        ReportDebugMessage("Load failed; return value is 0\n");
    RefreshHeapFreeSpaceSamples();
    return result;
}

// Reads an archive entry into caller storage, falling back to a file read without an image. Returns how many
// bytes it read, of a packed entry the size before it is unpacked.
int LoadResourceIntoBuffer(const char* path, void* out, int limit, int archive)
{
    void* image = 0;
    int mode = RESOURCE_READ_NOTHING;
    int offset;
    int result = 0;
    int size = 0;
    ResolveResourceArchive(archive, &image, &mode);
    switch (mode) {
    case RESOURCE_READ_NOTHING:
        break;
    case RESOURCE_READ_IN_PLACE:
        if (image) {
            BIG_locate(image, path, 0, &offset, &size);
            if (size > limit)
                size = limit;
            MEM_copy(out, (char*)image + offset, size);
        } else {
            size = ReadResourceFileIntoBuffer(path, out, limit);
        }
        break;
    case RESOURCE_READ_COPY:
        if (image) {
            BIG_locate(image, path, 0, &offset, &size);
            if (unpacksize((char*)image + offset))
                unpack((char*)image + offset, out);
            else
                MEM_copy(out, (char*)image + offset, size);
            break;
        }
        // Without an image, read directly into caller storage.
    case RESOURCE_READ_FILE:
        size = ReadResourceFileIntoBuffer(path, out, limit);
        break;
    }
    result = size;
    return result;
}

// An archive entry can borrow its storage from a mounted image.
extern "C" void ReleaseResourceArchiveBuffer(void* buffer, int archive)
{
    void* image = 0;
    int mode = RESOURCE_READ_NOTHING;
    ResolveResourceArchive(archive, &image, &mode);
    switch (mode) {
    case RESOURCE_READ_NOTHING:
        break;
    case RESOURCE_READ_IN_PLACE:
        if (image)
            break;
        // A file read without an image releases its own buffer.
    case RESOURCE_READ_COPY:
        MEM_free(buffer);
        break;
    case RESOURCE_READ_FILE:
        MEM_free(buffer);
        break;
    }
}

// Submit a read into caller-provided storage and return the request token.
int LoadResourceAsyncIntoBuffer(const char* path, void* buffer, int length)
{
    return ASYNCFILE_loadat(path, buffer, length);
}

// Check whether a resource file exists and discard the result after a media error.
extern "C" int ResourceFileExists(const char* path, int)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = FILE_exists(path);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Measure the file and discard the result after a media error.
extern "C" int GetResourceFileSize(const char* path)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = FILE_size(path);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Load just the archive header while checking the shared media status.
extern "C" void* LoadResourceArchiveHeader(const char* path, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = FILE_loadbigheader(path, flags);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read a packed file under the shared resource error check.
extern "C" void* LoadPackedResourceFile(const char* path, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = FILE_loadpacked(path, flags);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read a packed resource into the caller's existing destination.
extern "C" int LoadPackedResourceIntoBuffer(const char* path, void* buffer, int length)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = FILE_loadpackedat(path, buffer, length);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Measure the decoded resource length before reserving storage.
extern "C" int GetPackedResourceSize(const char* path)
{
    int result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = FILE_sizepackz(path);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read the whole file into allocated storage with the extra allocation flag set.
extern "C" void* ReadResourceFileWithExtraFlag(const char* path, int* length, int flags)
{
    FILEOP op = FILESYS_open(path, 33, 0, 0);
    FILESYS_waitop(op);
    HANDLE_def* handle = reinterpret_cast<HANDLE_def*>(FILESYS_completeop(op));
    op = FILESYS_size(handle, 0, 0);
    FILESYS_waitop(op);
    *length = FILESYS_completeop(op);
    char* buffer = new ((cMemHeap*)(flags | 0x400)) char[*length];
    op = FILESYS_read(handle, 0, buffer, *length, 0, 0);
    FILESYS_waitop(op);
    FILESYS_completeop(op);
    FILESYS_closesync(handle, 0);
    return buffer;
}

// Read the whole file into storage allocated with the supplied flags.
extern "C" void* ReadResourceFile(const char* path, int* length, int flags)
{
    FILEOP op = FILESYS_open(path, 33, 0, 0);
    FILESYS_waitop(op);
    HANDLE_def* handle = reinterpret_cast<HANDLE_def*>(FILESYS_completeop(op));
    op = FILESYS_size(handle, 0, 0);
    FILESYS_waitop(op);
    *length = FILESYS_completeop(op);
    char* buffer = new ((cMemHeap*)flags) char[*length];
    op = FILESYS_read(handle, 0, buffer, *length, 0, 0);
    FILESYS_waitop(op);
    FILESYS_completeop(op);
    FILESYS_closesync(handle, 0);
    return buffer;
}

// Read a whole resource file and check the shared media status.
extern "C" void* LoadResourceFile(const char* path, int* length, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = ReadResourceFile(path, length, flags);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Read a whole resource file with the extra allocation flag and check the media status.
extern "C" void* LoadResourceFileWithExtraFlag(const char* path, int* length, int flags)
{
    void* result;
    int tries = 1;
    int error;
    do {
        SetResourceReadError(&gResourceReadStatus, 0);
        result = ReadResourceFileWithExtraFlag(path, length, flags);
        error = gResourceReadStatus.GetError();
    } while (error && --tries > 0);

    error = gResourceReadStatus.GetError();
    if (error) {
        PollMediaAfterResourceError(path);
        return 0;
    }
    return result;
}

// Select the existing archive image and how the caller should read it.
extern "C" void ResolveResourceArchive(int archive, void** image, int* mode)
{
    switch (archive) {
    case 0:
        return;
    case 1:
        *image = gStartupArchive;
        *mode = RESOURCE_READ_IN_PLACE;
        return;
    case 2:
        *image = gPurgeArchive;
        *mode = RESOURCE_READ_IN_PLACE;
        return;
    case 3:
        *mode = RESOURCE_READ_COPY;
        return;
    case 4:
        *image = gDatabaseArchive;
        *mode = RESOURCE_READ_COPY;
        return;
    case 5:
        *image = gScheduleArchive;
        *mode = RESOURCE_READ_COPY;
        return;
    case 6:
        *image = gRookieArchive;
        *mode = RESOURCE_READ_COPY;
        return;
    case 7:
        *image = gProgressArchive;
        *mode = RESOURCE_READ_COPY;
        return;
    case 8:
        *image = gStadiumArchive;
        *mode = RESOURCE_READ_COPY;
        return;
    case 9:
        *image = gUnloadedArchive;
        *mode = RESOURCE_READ_COPY;
        return;
    case 10:
        *image = gFrontendMiscArchive;
        *mode = RESOURCE_READ_IN_PLACE;
        return;
    case 11:
        *image = gCrowdSoundArchive;
        *mode = RESOURCE_READ_IN_PLACE;
        return;
    case 12:
        *image = gSpeechArchive;
        *mode = RESOURCE_READ_IN_PLACE;
        return;
    case 13:
        *image = gTemporaryArchive;
        *mode = RESOURCE_READ_IN_PLACE;
        return;
    case 14:
        *image = 0;
        *mode = RESOURCE_READ_FILE;
        return;
    }
}

// Enter the drive and reset polling routine after a resource read fails.
extern "C" void PollMediaAfterResourceError(const char*)
{
    PollPlatformResetAndDrive(1, 0);
}

// Set the shared resource error while holding its lock.
extern "C" void SetResourceReadError(ResourceReadStatus* status, int error)
{
    MUTEX_lock(&status->mutex);
    status->error = error;
    MUTEX_unlock(&status->mutex);
}

const int gLogoFileSize = 103000;

// Enter an empty cache before acquiring its backing buffers.
ResourceArchiveCache::ResourceArchiveCache()
{
    stamp = 0;
    bufferPoolReady = 0;
    for (int i = 0; i < 132; ++i) {
        ResourceArchiveRecord& record = records[i];
        record.data = 0;
        record.buffer = 0;
        record.path[0] = 0;
        record.count = 0;
    }
    for (int i = 0; i < 20; ++i) {
        ResourceLoadGroup& group = groups[i];
        group.id = -1;
        group.stamp = 0;
        group.count = 0;
        group.buffer = 0;
        group.path[0] = 0;
    }
}

// Expand the opaque RGB555 or translucent ARGB3444 form into ARGB channels.
extern "C" unsigned int ExpandRGB5A3(unsigned short color)
{
    if (color & 0x8000) {
        unsigned int red = (color & 0x7c00) << 9;
        unsigned int green = (color & 0x03e0) << 6;
        unsigned int blue = (color & 0x001f) << 3;
        return 0xff000000 | red | green | blue;
    }
    return ((color & 0x7000) << 17) | ((color & 0x0f00) << 12) |
        ((color & 0x00f0) << 8) | ((color & 0x000f) << 4);
}

// Puts together the two halves of each picture: the destination has the transparency, and the source
// the colours, as numbers into a palette.
void CopyPictureColors(void* destination, void* source)
{
    int count = ((SHAPEFILE*)source)->num;
    for (int i = 0; i < count; ++i) {
        SHAPE* picture = GetShape(source, i);
        SHAPE* target = SHAPE_find(destination, SHAPE_longname(picture));
        int width = picture->width;
        int height = picture->height;
        const SHAPE* palette = SHAPE_clut(picture);
        for (int x = 0; x < width; ++x) {
            for (int y = 0; y < height; ++y) {
                int index = SHAPE_readpixel(picture, x, y, 0);
                unsigned short packed = ((const unsigned short*)INLINESHAPE_data(palette))[index];
                unsigned int color = ExpandRGB5A3(packed) & 0x00ffffff;
                unsigned int alpha = SHAPE_readpixel(target, x, y, 0) & 0xff000000;
                SHAPE_writepixel(target, x, y, 0, color | alpha);
            }
        }
    }
}

// Unpacks the companion buffers, then flushes the assembled resource range.
extern "C" void UnpackArchiveRecordBuffers(void* destination, const ResourceArchiveRecord* record)
{
    unpack(record->buffer, destination);
    char* source = new (reinterpret_cast<cMemHeap*>(0x100)) char[unpacksize(record->data)];
    unpack(record->data, source);
    CopyPictureColors(destination, source);
    delete[] source;
    DCStoreRange(destination, 0x19260);
}

// Copies the directory entries when its first shape has no comment block.
extern "C" void CopyArchiveEntryNames(ResourceArchiveRecord* record, SHAPEFILE* directory)
{
    char* base = reinterpret_cast<char*>(directory);
    if (!SHAPE_comment(reinterpret_cast<SHAPE*>(base + directory->tbl[0].offset))) {
        int count = directory->num;
        if (count > 0) {
            char (*name)[5] = record->entryNames;
            const char* offsetWord = reinterpret_cast<const char*>(&directory->tbl[0].offset);
            int remaining = count;
            do {
                int offset = *reinterpret_cast<const int*>(offsetWord);
                offsetWord += sizeof(SHAPETABLEENTRY);
                strcpy(*name, SHAPE_longname(reinterpret_cast<SHAPE*>(base + offset)));
                ++name;
            } while (--remaining != 0);
        }
        record->count = count;
    }
}

// Allocate one backing buffer per load group before marking the pool ready.
extern "C" void AllocateResourceLoadGroupBuffers(ResourceArchiveCache* cache)
{
    for (int i = 0; i < 20; ++i)
        cache->groups[i].buffer = new ((cMemHeap*)0x400) char[(gLogoFileSize + 31) & ~31];
    cache->bufferPoolReady = 1;
}

int IsResourceArchiveRecordEmpty(ResourceArchiveCache* cache, const ResourceArchiveRecord* record);
ResourceArchiveRecord* FindFreeArchiveRecord(ResourceArchiveCache* cache);

// Copies both buffers, allocating the backing storage for an empty record.
void CopyArchiveRecordStorage(ResourceArchiveCache* cache, ResourceArchiveRecord* record,
                              const char* data, int dataSize, const char* buffer, int bufferSize)
{
    if (IsResourceArchiveRecordEmpty(cache, record)) {
        record->data = new ((cMemHeap*)GetArchiveMemoryClassId(GetArchiveMemoryClass())) char[dataSize];
        record->buffer = new ((cMemHeap*)GetArchiveMemoryClassId(GetArchiveMemoryClass())) char[bufferSize];
    }
    memcpy(record->data, data, dataSize);
    memcpy(record->buffer, buffer, bufferSize);
}

// Keeps both companion buffers in a vacant archive cache record.
extern "C" void PrimeResourceArchiveRecord(ResourceArchiveCache* cache, const char* name)
{
    ResourceArchiveRecord* record = FindFreeArchiveRecord(cache);
    if (record) {
        int dataSize = 0;
        char* data = (char*)LoadResource(name, 0x500, 14, &dataSize);
        dataSize = (dataSize + 31) & ~31;
        char* directory = new (reinterpret_cast<cMemHeap*>(0x500)) char[unpacksize(data)];
        unpack(data, directory);
        CopyArchiveEntryNames(record, reinterpret_cast<SHAPEFILE*>(directory));
        delete[] directory;

        char path[1024] = "";
        strncpy(path, name, sizeof(path));
        path[0] = 'a';
        path[sizeof(path) - 1] = '\0';
        int bufferSize = 0;
        char* buffer = (char*)LoadResource(path, 0x100, 13, &bufferSize);
        bufferSize = (bufferSize + 31) & ~31;
        CopyArchiveRecordStorage(cache, record, data, dataSize, buffer, bufferSize);
        ReleaseResourceArchiveBuffer(buffer, 13);
        strcpy(record->path, name);
        delete[] data;
    }
}

// A record is vacant once both of its storage pointers have been cleared.
int IsResourceArchiveRecordEmpty(ResourceArchiveCache*, const ResourceArchiveRecord* record)
{
    int empty = 0;
    if (!record->data)
        empty = record->buffer == 0;
    return empty;
}

// Returns the first record whose two storage slots are available.
ResourceArchiveRecord* FindFreeArchiveRecord(ResourceArchiveCache* cache)
{
    for (int index = 0; index < 132; ++index) {
        ResourceArchiveRecord* record = &cache->records[index];
        if (IsResourceArchiveRecordEmpty(cache, record))
            return record;
    }
    return 0;
}

// Find the first active group containing the requested texture.
extern "C" ResourceLoadGroup* FindResourceLoadGroup(ResourceArchiveCache* cache, EAGL::TAR* texture)
{
    for (int i = 0; i < 20; ++i) {
        ResourceLoadGroup& group = cache->groups[i];
        if (group.id == -1)
            continue;
        for (int j = 0; j < group.count; ++j) {
            if (group.entries[j] == texture)
                return &group;
        }
    }
    return 0;
}

// Append a texture to the group's assigned list.
extern "C" void AddResourceLoadGroupEntry(ResourceLoadGroup* group, EAGL::TAR* texture)
{
    group->entries[group->count++] = texture;
}

// Searches populated records for the archived entry name.
ResourceArchiveRecord* FindArchiveRecordByEntryName(ResourceArchiveCache* cache, const char* name)
{
    for (int index = 0; index < 132; ++index) {
        ResourceArchiveRecord* record = &cache->records[index];
        if (!IsResourceArchiveRecordEmpty(cache, record)) {
            int count = record->count;
            int entry = 0;
            if (entry < count) {
                const char (*entryName)[5] = record->entryNames;
                do {
                    if (strcmp(*entryName, name) == 0)
                        return record;
                    ++entry;
                    ++entryName;
                } while (entry < count);
            }
        }
    }
    return 0;
}

// Reuse a free group first, or recycle the group with the oldest stamp.
extern "C" ResourceLoadGroup* AcquireResourceLoadGroup(ResourceArchiveCache* cache)
{
    ResourceLoadGroup* oldest = 0;
    for (int i = 0; i < 20; ++i) {
        ResourceLoadGroup* group = &cache->groups[i];
        if (group->id != -1) {
            if (!oldest || group->stamp < oldest->stamp)
                oldest = group;
        } else {
            ResetResourceLoadGroup(cache, group);
            return group;
        }
    }
    ResetResourceLoadGroup(cache, oldest);
    return oldest;
}

// Release the active resource association and reset the group's assigned entries.
extern "C" void ResetResourceLoadGroup(ResourceArchiveCache* cache, ResourceLoadGroup* group)
{
    if (group->id != -1)
        gAssetManager->ReleaseShapeFile(group->path, 0);
    group->id = -1;
    group->count = 0;
    group->path[0] = 0;
    for (int i = 0; i < 7; ++i)
        group->entries[i] = 0;
    group->stamp = cache->stamp + 1;
}

// Reset all twenty load groups through the same single-group operation.
extern "C" void ResetResourceLoadGroups(ResourceArchiveCache* cache)
{
    for (int i = 0; i < 20; ++i)
        ResetResourceLoadGroup(cache, &cache->groups[i]);
}

// Releases the cache storage and marks the backing-buffer pool unavailable.
void ReleaseResourceArchiveCache(ResourceArchiveCache* cache)
{
    cache->bufferPoolReady = 0;
    for (int i = 0; i < 132; ++i) {
        if (!IsResourceArchiveRecordEmpty(cache, &cache->records[i])) {
            if (cache->records[i].data) {
                delete[] cache->records[i].data;
                cache->records[i].data = 0;
            }
            if (cache->records[i].buffer) {
                delete[] cache->records[i].buffer;
                cache->records[i].buffer = 0;
            }
        }
    }
    for (int i = 0; i < 20; ++i) {
        ResetResourceLoadGroup(cache, &cache->groups[i]);
        if (cache->groups[i].buffer) {
            delete[] cache->groups[i].buffer;
            cache->groups[i].buffer = 0;
        }
    }
}

// Set the value used to stamp a reset load group.
extern "C" void SetResourceArchiveCacheStamp(ResourceArchiveCache* cache, int stamp)
{
    cache->stamp = stamp;
}

// Initializes all three tracks and marks the previous time as unsampled.
ResourcePoller::ResourcePoller(cTPScene* owner)
{
    mTracks[0].mFlags = 0;
    mTracks[1].mFlags = 0;
    mTracks[2].mFlags = 0;
    mTracks[0].mOffsetU = 0.0f;
    mTracks[0].mOffsetV = 0.0f;
    mTracks[1].mOffsetU = 0.0f;
    mTracks[1].mOffsetV = 0.0f;
    mTracks[2].mOffsetU = 0.0f;
    mTracks[2].mOffsetV = 0.0f;
    previousTime = -1.0f;
    elapsedTime = 0.0f;
    scene = owner;
}

// Creates the poller on the first request and retains it for subsequent requests.
ResourcePoller* GetResourcePoller(cTPScene* scene)
{
    if (!gResourcePoller)
        gResourcePoller = new ((cMemHeap*)0x400) ResourcePoller(scene);
    return gResourcePoller;
}

// Release the cached resource poller and clear its pointer.
extern "C" void ReleaseResourcePoller()
{
    if (gResourcePoller) {
        ::operator delete(gResourcePoller);
        gResourcePoller = 0;
    }
}

// Records zero while the previous scene time is negative, otherwise the elapsed time.
void UpdateResourcePollerTime(ResourcePoller* poller)
{
    float time = poller->scene->GetTime();
    poller->elapsedTime = poller->previousTime < 0.0f ? 0.0f : time - poller->previousTime;
    poller->previousTime = time;
}

// Moves the texture of one of the boards of the batting minigame. The picture on the board of a ramp in
// use runs on with the time since the last update, and is from the lower half of the texture.
void ResourcePoller::MoveRampTexture(int event, cTextureAnimRecord* record, float time, cTextureAnims*)
{
    if (event == saRAMPLEFT)
        mActiveTrack = &mTracks[0];
    if (event == saRAMPRIGHT)
        mActiveTrack = &mTracks[1];
    if (event == saRAMPCENTER)
        mActiveTrack = &mTracks[2];
    if (mActiveTrack->mFlags & RAMP_MOVES) {
        mActiveTrack->mOffsetU += elapsedTime * record->mSpeedU;
        mActiveTrack->mOffsetV += elapsedTime * record->mSpeedV;
        if (mActiveTrack->mOffsetU > 1.0f)
            mActiveTrack->mOffsetU -= 1.0f;
        if (mActiveTrack->mOffsetV > 1.0f)
            mActiveTrack->mOffsetV -= 1.0f;
        // Without effect: one of the calls below sets the offset again, with the same U and a fixed V, so the picture
        // never moves in V.
        record->SetOffset(mActiveTrack->mOffsetU, mActiveTrack->mOffsetV);
    }
    if (mActiveTrack->mFlags & RAMP_LIT)
        record->SetOffset(mActiveTrack->mOffsetU, 0.5f);
    else
        record->SetOffset(mActiveTrack->mOffsetU, 0.0f);
}

// Nothing is loaded yet.
cBatModels::cBatModels()
    : mArchive(0)
{
}

// Lets go of the textures and the bats. The loader of the shadow is left to its own destructor. The destructors of the
// other two run as well, and find nothing.
cBatModels::~cBatModels()
{
    if (mArchive) {
        ReleaseResourceArchiveBuffer(mArchive, 1);
        mArchive = 0;
    }
    ReleaseResourceLoaderHandle(&mBatLoader);
    ReleaseResourceLoaderHandle(&mBrokenBatLoader);
}

// Loads the textures of the bats, then the models that use them.
void cBatModels::Load()
{
    char path[64];
    sprintf(path, "models/textures/bat.%s", "gsh");
    mArchive = LoadResource(path, 0x400, 1, 0);
    LoadBats();
    LoadBatShadow();
}

// The bat in one of its colours.
RenderModelSnapshot cBatModels::CopyBat(int index) const
{
    return mBats[index];
}

// The broken bat in one of its colours.
RenderModelSnapshot cBatModels::CopyBrokenBat(int index) const
{
    return mBrokenBats[index];
}

// The names of the two groups of a broken bat, and of the bat's shadow: the handle and the barrel.
enum { kBatParts = 2 };
extern const char* gBatPartNames[kBatParts];

// Loads the same bat in each of its colours. The file has a model for each, and the archive a texture.
void cBatModels::LoadModels(const char* path, ResourceLoaderHandle* loader, RenderModelSnapshot* models,
                                    const char* const* names, int count)
{
    int size;
    loader->mImage = LoadResource(path, 0x400, 1, &size);
    loader->mArchive = 1;
    loader->mLoader = new EAGL::DynamicLoader(loader->mImage, size, FindRenderVariable);
    int index = 0;
    for (unsigned char i = 0; i < kBatColours; i++) {
        EAGL::DynamicLoader::Symbol symbol;
        loader->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
        EAGL::Model* model = (EAGL::Model*)symbol.data;
        char name[16];
        sprintf(name, "%dbat", i + 1);
        model->SetTexture("batl", SHAPE_find(mArchive, name));
        LightModel(model);
        models[i].SetModel(model);
        if (names)
            models[i].BindGroups(names, count, 0);
    }
}

// Loads the bats, and the broken bats with their two parts.
void cBatModels::LoadBats()
{
    LoadModels("models/bat.o", &mBatLoader, mBats, 0, 0);
    const char* const* parts = gBatPartNames;
    LoadModels("models/brknbat.o", &mBrokenBatLoader, mBrokenBats, parts, kBatParts);
}

// Loads the model that the bats' shadow is drawn with.
void cBatModels::LoadBatShadow()
{
    const char* const* parts = gBatPartNames;
    mBatShadow.Load(&mBatShadowLoader, "models/batshadw.o", parts, kBatParts);
}

// Called after the players' light has changed, with every bat. The routine that gets them is empty.
void cBatModels::LightModels()
{
    for (unsigned char i = 0; i < kBatColours; i++)
        LightModel(mBats[i].GetModel());
    for (unsigned char i = 0; i < kBatColours; i++)
        LightModel(mBrokenBats[i].GetModel());
}

void DumpMemory();
// The first function of the code that only the franchise modes load, DatabaseQuantizedValues::Clear.
extern "C" void Clear__23DatabaseQuantizedValues();
extern char lbl_8052A208[];
extern char lbl_805A2BB0[];

// The one set of memory regions.
cResourceMemoryPools* gResourceMemoryPools = 0;

// The region that each pool is in.
const int cResourceMemoryPools::sRegionOfPool[2] = { 1, 0 };

// Describes each backing span and records its original checksum before any reuse.
cResourceMemoryPools::cResourceMemoryPools()
{
    unsigned int firstAddress = reinterpret_cast<unsigned int>(DumpMemory);
    char* first = reinterpret_cast<char*>(firstAddress);
    mRegions[0].mBase = first;
    mRegions[0].mBackingSize = reinterpret_cast<unsigned int>(lbl_8052A208) - firstAddress;
    mRegions[0].mMemoryClass = 0;
    mRegions[0].mUsableCapacity = 0;
    mRegions[0].mActive = 0;
    mRegions[0].mChecksum = MEM_crc32(first, mRegions[0].mBackingSize);
    mRegions[0].mArchivePath = "frontend_codeoverlay.bin";

    unsigned int secondAddress = reinterpret_cast<unsigned int>(Clear__23DatabaseQuantizedValues);
    char* second = reinterpret_cast<char*>(secondAddress);
    mRegions[1].mBase = second;
    mRegions[1].mBackingSize = reinterpret_cast<unsigned int>(lbl_805A2BB0) - secondAddress;
    mRegions[1].mMemoryClass = 0;
    mRegions[1].mUsableCapacity = 0;
    mRegions[1].mActive = 0;
    mRegions[1].mChecksum = MEM_crc32(second, mRegions[1].mBackingSize);
    mRegions[1].mArchivePath = "database_codeoverlay.bin";
}

// Retains one set of memory regions for callers to share.
cResourceMemoryPools* GetResourceMemoryPools()
{
    if (!gResourceMemoryPools)
        gResourceMemoryPools = new cResourceMemoryPools;
    return gResourceMemoryPools;
}

// Restores both regions, opens both regions, or opens just the first.
void cResourceMemoryPools::SetPoolMode(int mode)
{
    OnRegionsChange();
    switch (mode) {
        case 0:
            RestoreRegion(mRegions[0]);
            RestoreRegion(mRegions[1]);
            break;
        case 1:
            OpenRegion(mRegions[0]);
            OpenRegion(mRegions[1]);
            break;
        case 2:
            OpenRegion(mRegions[0]);
            break;
    }
}

// Converts an external pool selector to the registered memory class.
int cResourceMemoryPools::GetMappedMemoryClass(int index) const
{
    return mRegions[sRegionOfPool[index]].mMemoryClass;
}

// The archive that the code comes back from.
static const char gOverlayArchiveName[] = "ovlay.big";

// Checks the original contents before clearing the backing region for use as a pool.
void cResourceMemoryPools::OpenRegion(Region& region)
{
    cExceptionHandler* report = cExceptionHandler::Get();
    unsigned int checksum = MEM_crc32(region.mBase, region.mBackingSize);
    report->RelAssert(checksum == region.mChecksum, "PrepareForDataUsage(): Code section corrupted.");
    region.mActive = 1;
    memset(region.mBase, 0, region.mBackingSize);
    OnRegionCleared(region);
    RegisterRegion(region);
    OnRegionsChange();
}

// Drops the pool, reloads its original backing bytes, and checks their checksum.
void cResourceMemoryPools::RestoreRegion(Region& region)
{
    OnRegionsChange();
    region.mActive = 0;
    RemoveRegion(region);
    memset(region.mBase, 0, region.mBackingSize);
    HANDLE_def* archive = 0;
    FILESYS_addbigsync(gOverlayArchiveName, 0x100, 0, &archive);
    int length = GetPackedResourceSize(region.mArchivePath);
    LoadPackedResourceIntoBuffer(region.mArchivePath, region.mBase, length);
    FILESYS_delbigsync(archive, 0);
    archive = 0;
    cExceptionHandler* report = cExceptionHandler::Get();
    unsigned int checksum = MEM_crc32(region.mBase, region.mBackingSize);
    report->RelAssert(checksum == region.mChecksum, "RestoreOverlay(): Code section corrupted.");
}

// Leave space at the ends of the backing region before registering its memory class.
void cResourceMemoryPools::RegisterRegion(Region& region)
{
    region.mMemoryClass = MEMCLASS_findunused();
    int capacity = region.mBackingSize - 32;
    char* regionBase = (char*)region.mBase + 16;
    region.mUsableCapacity = MEMCLASS_create(region.mMemoryClass, "overlay",
        regionBase, capacity, 32, 32, 0, 0, 0, 1);
}

// Drop the arena's memory class and reset its usable capacity.
void cResourceMemoryPools::RemoveRegion(Region& region)
{
    MEMCLASS_purge(region.mMemoryClass);
    MEMCLASS_remove(region.mMemoryClass);
    region.mMemoryClass = 0;
    region.mUsableCapacity = 0;
}

// Called with a region that is cleared and about to be registered. Does nothing.
void cResourceMemoryPools::OnRegionCleared(Region&)
{
}

// Called around every change of the regions. Does nothing.
void cResourceMemoryPools::OnRegionsChange()
{
}

// Return the usable capacity established when the pool was created.
int cResourceMemoryPools::GetCapacity(int pool)
{
    return mRegions[pool].mUsableCapacity;
}

// The free space counter is maintained by the memory class for this arena.
int cResourceMemoryPools::GetUnusedBytes(int pool)
{
    return MEM_totalunused(mRegions[pool].mMemoryClass);
}

// The shapes of the bodies, of which there is one set.
cCollisionResource* gCollisionResource = 0;

// What GeomLib does through the game: it takes its memory from the game's heap. A failed check and a message go nowhere.
class cGeomHost : public GeomLibHost {
public:
    virtual void Assert(bool, const char*, int) {}
    virtual void Print(const char*) {}
    virtual void* Alloc(unsigned int size, const char*) { return MEM_allocsize(size); }
    virtual void Free(void* block) { MEM_free(block); }
    virtual int GetSize(void* block) { return MEM_size(block); }
};

static cGeomHost gGeomHost;

// What the shapes of the players' bodies are made of. The first is used for a name that isn't here.
enum { kBodyMaterials = 3 };
static GeomMaterial gBodyMaterials[kBodyMaterials] = {
    GeomMaterial("Helmet", 0.1f, 0.1f, 0.001f, 0.2f, 0.48f),
    GeomMaterial("MediumPadding", 0.5f, 0.2f, 0.001f, 0.7f, 0.75f),
    GeomMaterial("Skeleton", 0.1f, 0.1f, 0.001f, 0.7f, 0.2f),
};

cCollisionResource* gGameCollisionResource;

// Register the collision resource before the geometry is loaded.
cCollisionResource::cCollisionResource()
    : mGeometry(0), mGeometryFile(0)
{
    gCollisionResource = this;
}

// Free the loaded geometry and discard the separate file reference.
cCollisionResource::~cCollisionResource()
{
    if (mGeometry) {
        MEM_free(mGeometry);
        mGeometry = 0;
    }
    if (mGeometryFile)
        mGeometryFile = 0;
}

// Return the collision resource whose geometry is shared by the runtime.
cCollisionResource* GetCollisionResource()
{
    return gCollisionResource;
}

// How many bones have a shape.
int gNumShapedNodes = 0;

// The names of the parts of a body in a shape file, in the order of eBodyPart.
const char* sBodyPartNames[BODYPART_NONE + 1] = {
    "_head", "_ruarm", "_luarm", "_torso", "_belly", "_rfoot", "_lfoot", "_rshin", "_lshin", "_ruleg",
    "_luleg", "_helmet", "skeleton", "_rforarm", "_lforarm", "",
};

// Answers GeomLib's questions about the names in the shape file of the players' bodies: the number of a bone, the
// material of a shape, or the part of the body that a shape stands for.
static bool FindShapeName(int kind, const char* name, int* number, int* material)
{
    bool found = false;
    int i;
    switch (kind) {
    case GEOM_NAME_BONE:
        if (strcasecmp(name, "Head") == 0)
            *number = cSkeletonNodes::sHead;
        else if (strcasecmp(name, "UpperSpine") == 0)
            *number = cSkeletonNodes::sUpperSpine;
        else if (strcasecmp(name, "LowerSpine") == 0)
            *number = cSkeletonNodes::sLowerSpine;
        else if (strcasecmp(name, "RFoot") == 0)
            *number = cSkeletonNodes::sRFoot;
        else if (strcasecmp(name, "RShin") == 0)
            *number = cSkeletonNodes::sRShin;
        else if (strcasecmp(name, "RLeg") == 0)
            *number = cSkeletonNodes::sRLeg;
        else if (strcasecmp(name, "LFoot") == 0)
            *number = cSkeletonNodes::sLFoot;
        else if (strcasecmp(name, "LShin") == 0)
            *number = cSkeletonNodes::sLShin;
        else if (strcasecmp(name, "LLeg") == 0)
            *number = cSkeletonNodes::sLLeg;
        // The twist bones have numbers of their own, but their shapes go on the forearms.
        else if (strcasecmp(name, "RForearmTwist") == 0)
            *number = cSkeletonNodes::sRForearm;
        else if (strcasecmp(name, "LForearmTwist") == 0)
            *number = cSkeletonNodes::sLForearm;
        else if (strcasecmp(name, "RArm") == 0)
            *number = cSkeletonNodes::sRArm;
        else if (strcasecmp(name, "LArm") == 0)
            *number = cSkeletonNodes::sLArm;
        // EA's mistake: a name that isn't above leaves *number as it was, and GeomLib has not set it.
        found = *number >= 0;
        if (found)
            cSkeletonNodes::sShapedNodes[gNumShapedNodes++] = *number;
        break;
    case GEOM_NAME_MATERIAL: {
        GeomMaterial* candidate = gBodyMaterials;
        for (i = 0; i < kBodyMaterials; candidate++, i++) {
            if (strcasecmp(candidate->mName, name) == 0) {
                *material = (int)candidate;
                found = true;
                break;
            }
        }
        if (!found) {
            *material = (int)gBodyMaterials;
            found = true;
        }
        break;
    }
    case GEOM_NAME_PART:
        *number = -1;
        for (i = 0; i <= BODYPART_NONE; i++) {
            if (strcasecmp(sBodyPartNames[i], name) == 0) {
                *number = i;
                found = true;
                break;
            }
        }
        break;
    }
    return found;
}

// Starts GeomLib and loads the shapes that the ball can hit a player on.
void cCollisionResource::Load()
{
    new ((cMemHeap*)0) GeomLib;
    gGeomLib->Init(&gGeomHost, 100);
    mGeometryFile = (GeomFileHeader*)LoadResource("models/collbody.gld", 0, 1, 0);
    mGeometry = gGeomLib->Load(mGeometryFile, true, FindShapeName);
}

// The head and the arms up to the elbow, the chest and the helmet are high; the belly and all below it, and the forearms,
// are not.
bool IsHighBodyPart(int part)
{
    switch (part) {
    case BODYPART_HEAD:
    case BODYPART_RIGHT_UPPER_ARM:
    case BODYPART_LEFT_UPPER_ARM:
    case BODYPART_TORSO:
    case BODYPART_HELMET:
        return true;
    default:
        return false;
    }
}

// The loader releases its runtime objects before the mounted image is released.
extern "C" void ReleaseResourceLoaderHandle(ResourceLoaderHandle* handle)
{
    if (handle->mLoader) {
        delete handle->mLoader;
        handle->mLoader = 0;
    }
    if (handle->mImage) {
        ReleaseResourceArchiveBuffer(handle->mImage, handle->mArchive);
        handle->mImage = 0;
    }
}

// Starts the entry with no references and its state cleared.
ResourceRegistryEntry::ResourceRegistryEntry() : mReferenceCount(0), mState(0)
{
}

// The registry removes entries after dropping their references.
ResourceRegistryEntry::~ResourceRegistryEntry()
{
}

// The name is not kept in the finished game.
void ResourceRegistryEntry::SetName(const char*)
{
}

// Bind fills the loader and backing pointers after construction.
ResourceLoaderRecord::ResourceLoaderRecord()
{
    mAnimationCount = 0;
    mReferenceCount = 0;
    mReleasePending = 0;
}

// The owner releases the loaded resources before destroying this record.
ResourceLoaderRecord::~ResourceLoaderRecord()
{
}

// Stores the name, section pointers and loader supplied by the resource reader.
void ResourceLoaderRecord::Bind(const char* name, void* data, void* relocations, EAGL::DynamicLoader* loader)
{
    strcpy(mName, name);
    mData = data;
    mRelocations = relocations;
    mLoader = loader;
}

// Completes a pending release when the last reference is dropped.
void ResourceLoaderRecord::ReleaseReference()
{
    --mReferenceCount;
    if (mReleasePending && mReferenceCount == 0) {
        mReleasePending = 0;
        gAssetManager->UnloadAnimationBankFile(mName, 0);
    }
}

// Orders the two bounds along the shorter interval in a power-of-two period.
extern "C" void OrderWrappedInterval(int first, int second, int period, int* lower, int* upper)
{
    int mask = period - 1;
    int forward = (second - first) & mask;
    int reverse = (first - second) & mask;
    if (reverse < forward) {
        int temporary = first;
        first = second;
        second = temporary;
    }
    if (second < first)
        second += period;
    *lower = first;
    *upper = second;
}

// Reads wall.dat. It holds the walls once for each value of one of the game's tags, and only the ones
// for the tag's current value are kept.
StadiumWalls* ReadStadiumWalls(const char* text)
{
    char tag[24];
    float skipped;
    unsigned int remaining = strlen(text);
    int setCount = 0;
    StadiumWalls* walls = 0;
    ReadDelimitedIntInRange(&text, &remaining, &setCount, 0, 100000, '\n');
    for (int set = 0; set < setCount; ++set) {
        const char* token;
        int value;
        ReadDelimitedToken(&text, &token, &remaining, ',');
        strcpy(tag, token);
        ReadDelimitedIntInRange(&text, &remaining, &value, 0, 0x7FFFFFFF, '\n');
        if (value == GetResourceTagValue(gResourceTags, tag) || strcmp(tag, "NoTag") == 0) {
            int count = 0;
            ReadDelimitedIntInRange(&text, &remaining, &count, 0, 100000, '\n');
            walls = (StadiumWalls*)new ((cMemHeap*)0x100) char[sizeof(int) + count * sizeof(StadiumWalls::Triangle)];
            walls->mCount = count;
            for (int i = 0; i < walls->mCount; ++i) {
                for (int corner = 0; corner < 3; ++corner) {
                    ReadDelimitedFloat(&text, &remaining, &walls->mTriangles[i].mCorners[corner].x, ',');
                    ReadDelimitedFloat(&text, &remaining, &walls->mTriangles[i].mCorners[corner].y, ',');
                    ReadDelimitedFloat(&text, &remaining, &walls->mTriangles[i].mCorners[corner].z, '\n');
                }
            }
        } else {
            int count = 0;
            ReadDelimitedIntInRange(&text, &remaining, &count, 0, 100000, '\n');
            for (int i = 0; i < count; ++i) {
                for (int corner = 0; corner < 3; ++corner) {
                    ReadDelimitedFloat(&text, &remaining, &skipped, ',');
                    ReadDelimitedFloat(&text, &remaining, &skipped, ',');
                    ReadDelimitedFloat(&text, &remaining, &skipped, '\n');
                }
            }
        }
    }
    return walls;
}

// Counts the triangles of coll.dat that are there for the current values of the game's tags.
int CountStadiumColliders(const char* text)
{
    char tag[24];
    unsigned int remaining = strlen(text);
    int count = 0;
    int setCount = 0;
    int total = 0;
    ReadDelimitedIntInRange(&text, &remaining, &setCount, 0, 100000, '\n');
    for (int set = 0; set < setCount; ++set) {
        const char* token;
        int value;
        ReadDelimitedToken(&text, &token, &remaining, ',');
        strcpy(tag, token);
        ReadDelimitedIntInRange(&text, &remaining, &value, 0, 0x7FFFFFFF, '\n');
        int current = GetResourceTagValue(gResourceTags, tag);
        ReadDelimitedIntInRange(&text, &remaining, &count, 0, 100000, '\n');
        if (value <= current || strcmp(tag, "NoTag") == 0)
            total += count;
        for (int i = 0; i < count; ++i) {
            int kind = 0;
            ReadDelimitedIntInRange(&text, &remaining, &kind, 0x80000000, 0x7FFFFFFF, '\n');
            for (int corner = 0; corner < 3; ++corner) {
                float skipped = 0.0f;
                ReadDelimitedFloat(&text, &remaining, &skipped, ',');
                ReadDelimitedFloat(&text, &remaining, &skipped, ',');
                ReadDelimitedFloat(&text, &remaining, &skipped, '\n');
            }
        }
    }
    return total;
}

// Reads coll.dat. Each set of triangles is there from one value of a tag on, so more of them can be
// read for a higher value.
StadiumColliders* ReadStadiumColliders(const char* text)
{
    char tag[24];
    int total = CountStadiumColliders(text);
    int read = 0;
    int count = 0;
    unsigned int remaining = strlen(text);
    StadiumColliders* colliders =
        (StadiumColliders*)new ((cMemHeap*)0x100) char[sizeof(int) + total * sizeof(StadiumColliders::Triangle)];
    colliders->mCount = total;
    int setCount = 0;
    ReadDelimitedIntInRange(&text, &remaining, &setCount, 0, 100000, '\n');
    for (int set = 0; set < setCount; ++set) {
        const char* token;
        int value;
        ReadDelimitedToken(&text, &token, &remaining, ',');
        strcpy(tag, token);
        ReadDelimitedIntInRange(&text, &remaining, &value, 0, 0x7FFFFFFF, '\n');
        if (value <= GetResourceTagValue(gResourceTags, tag) || strcmp(tag, "NoTag") == 0) {
            ReadDelimitedIntInRange(&text, &remaining, &count, 0, 100000, '\n');
            for (int i = 0; i < count; ++i) {
                ReadDelimitedIntInRange(&text, &remaining, &colliders->mTriangles[read].mKind, 0x80000000,
                                        0x7FFFFFFF, '\n');
                for (int corner = 0; corner < 3; ++corner) {
                    ReadDelimitedFloat(&text, &remaining, &colliders->mTriangles[read].mCorners[corner].x, ',');
                    ReadDelimitedFloat(&text, &remaining, &colliders->mTriangles[read].mCorners[corner].y, ',');
                    ReadDelimitedFloat(&text, &remaining, &colliders->mTriangles[read].mCorners[corner].z, '\n');
                }
                ++read;
            }
        } else {
            int kind = 0;
            ReadDelimitedIntInRange(&text, &remaining, &count, 0, 100000, '\n');
            for (int i = 0; i < count; ++i) {
                ReadDelimitedIntInRange(&text, &remaining, &kind, 0x80000000, 0x7FFFFFFF, '\n');
                for (int corner = 0; corner < 3; ++corner) {
                    float skipped = 0.0f;
                    ReadDelimitedFloat(&text, &remaining, &skipped, ',');
                    ReadDelimitedFloat(&text, &remaining, &skipped, ',');
                    ReadDelimitedFloat(&text, &remaining, &skipped, '\n');
                }
            }
        }
    }
    return colliders;
}

// Moves a triangle.
static cBallparkTriangle Move(const cBallparkTriangle& triangle, const COORD3& offset)
{
    cBallparkTriangle moved = triangle;
    AddTo(moved.mCorner, offset);
    return moved;
}

// Sets one triangle of the three bags from its corners.
#define SET_BASE_TRIANGLE(index, a, b, c) \
    triangle.mCorner = a; \
    triangle.mSides[0] = Subtract(b, a); \
    triangle.mSides[1] = Subtract(c, a); \
    triangle.mNormal = Normalize(CrossProduct(triangle.mSides[1], triangle.mSides[0])); \
    mBaseTriangles[0][index] = Move(triangle, kBasePositions[0]); \
    mBaseTriangles[1][index] = Move(triangle, kBasePositions[1]); \
    mBaseTriangles[2][index] = Move(triangle, kBasePositions[2]);

// Makes the bags: a flat top and four sloping sides, two triangles each.
void cBallparkGeometry::BuildBases()
{
    mBaseTriangles[0] = new ((cMemHeap*)0) cBallparkTriangle[kBaseTriangles];
    mBaseTriangles[1] = new ((cMemHeap*)0) cBallparkTriangle[kBaseTriangles];
    mBaseTriangles[2] = new ((cMemHeap*)0) cBallparkTriangle[kBaseTriangles];
    // Half of the bag's side at the ground and at the top, in inches.
    const float height = 2.0f;
    const float bottom = 7.5f;
    const float top = 6.5f;
    COORD3 topA, topB, topC, topD;
    topA = topB = topC = topD = gZeroCoord3;
    COORD3 bottomA, bottomB, bottomC, bottomD;
    bottomA = bottomB = bottomC = bottomD = gZeroCoord3;
    topA.y = topB.y = topC.y = topD.y = height;
    topA.x = -top;
    topA.z = -top;
    bottomA.x = -bottom;
    bottomA.z = -bottom;
    topB.x = -top;
    topB.z = top;
    bottomB.x = -bottom;
    bottomB.z = bottom;
    topC.x = top;
    topC.z = top;
    bottomC.x = bottom;
    bottomC.z = bottom;
    topD.x = top;
    topD.z = -top;
    bottomD.x = bottom;
    bottomD.z = -bottom;
    cBallparkTriangle triangle;
    triangle.mSurface = kTriangleOther;
    SET_BASE_TRIANGLE(0, topA, topC, topB)
    SET_BASE_TRIANGLE(1, topA, topD, topC)
    SET_BASE_TRIANGLE(2, bottomB, topB, topC)
    SET_BASE_TRIANGLE(3, bottomB, topC, bottomC)
    SET_BASE_TRIANGLE(4, bottomA, topD, topA)
    SET_BASE_TRIANGLE(5, bottomA, bottomD, topD)
    SET_BASE_TRIANGLE(6, bottomC, topC, topD)
    SET_BASE_TRIANGLE(7, bottomC, topD, bottomD)
    SET_BASE_TRIANGLE(8, bottomA, topA, topB)
    SET_BASE_TRIANGLE(9, bottomA, topB, bottomB)
}

// Whether two corners of the walls are the same: they are within half a foot.
inline bool IsNear(const COORD2& a, const COORD2& b)
{
    const float distance = 6.0f;
    return Length(Subtract(a, b)) < distance;
}

// 1, -1 or 0, as a number is above, below or at 0.
inline float SignOrZero(float value)
{
    if (value > 0.0f)
        return 1.0f;
    if (value < 0.0f)
        return -1.0f;
    return 0.0f;
}

// A corner of the walls, seen from above.
struct cGroundPoint {
    COORD2 mPlace;
};

// The triangles of the walls stand upright, two for each piece of wall. Seen from above each is a line,
// so the lines are found first: corners that are close together are one, and the two triangles of a piece
// give one line, as high at each end as the higher of them. Then the lines are put in order around the
// field, and each is turned to face it.
cBallparkGeometry::cBallparkGeometry(StadiumWalls* walls, StadiumColliders* colliders)
{
    BuildBases();
    int i;
    int j;
    mHasOpenGround = 0;
    mStrips[1] = 0;
    mStrips[0] = 0;
    mStripCount[1] = 0;
    mStripCount[0] = 0;
    mTriangles = 0;
    int pointCount = 0;
    int edgeCount = 0;
    int count = walls->mCount;
    cGroundPoint* points = new ((cMemHeap*)0x100) cGroundPoint[count * 2];
    int* starts = new ((cMemHeap*)0x100) int[count];
    int* ends = new ((cMemHeap*)0x100) int[count];
    float* startHeights = new ((cMemHeap*)0x100) float[count];
    float* endHeights = new ((cMemHeap*)0x100) float[count];
    // The slope at which each sector starts. A quarter of the circle has four.
    for (i = 0; i < kQuarters; i++) {
        switch (i) {
            case 0:
                for (j = 0; j < kSectorsInQuarter; j++) {
                    float angle = j * ((float)M_PI / 8.0f);
                    mSectorSlopes[i][j] = tanf(angle);
                }
                break;
            case 1:
                for (j = 0; j < kSectorsInQuarter; j++) {
                    float angle = j * ((float)M_PI / 8.0f) + (float)M_PI / 2.0f;
                    angle += (float)M_PI / 8.0f;
                    mSectorSlopes[i][j] = tanf(angle);
                }
                break;
            case 2:
                for (j = 0; j < kSectorsInQuarter; j++) {
                    float angle = j * ((float)M_PI / 8.0f) + (float)M_PI;
                    mSectorSlopes[i][j] = tanf(angle);
                }
                break;
            case 3:
                for (j = 0; j < kSectorsInQuarter; j++) {
                    float angle = j * ((float)M_PI / 8.0f) + 3.0f * (float)M_PI / 2.0f;
                    angle += (float)M_PI / 8.0f;
                    mSectorSlopes[i][j] = tanf(angle);
                }
                break;
        }
    }
    for (i = 0; i < kQuarters; i++) {
        for (j = 0; j < kSectorsInQuarter; j++) {
            if (mSectorSlopes[i][j] < 0.00001f && mSectorSlopes[i][j] > -0.00001f)
                mSectorSlopes[i][j] = 0.0f;
        }
    }

    for (i = 0; i < count; i++) {
        COORD2 corners[3];
        float heights[3];
        for (j = 0; j < 3; j++) {
            corners[j].x = walls->mTriangles[i].mCorners[j].x;
            heights[j] = walls->mTriangles[i].mCorners[j].y;
            corners[j].y = walls->mTriangles[i].mCorners[j].z;
        }
        // Two of the corners are above each other. When they are the first two, the height of the third
        // is left behind with the second.
        if (IsNear(corners[0], corners[1])) {
            if (heights[0] < heights[1])
                heights[0] = heights[1];
            corners[1] = corners[2];
        } else if (IsNear(corners[0], corners[2])) {
            if (heights[0] < heights[2])
                heights[0] = heights[2];
        } else {
            if (heights[1] < heights[2])
                heights[1] = heights[2];
        }
        int found[2] = {-1, -1};
        for (j = 0; j < 2; j++) {
            for (int k = 0; k < pointCount; k++) {
                if (IsNear(corners[j], points[k].mPlace)) {
                    found[j] = k;
                    break;
                }
            }
        }
        for (j = 0; j < 2; j++) {
            if (found[j] == -1) {
                found[j] = pointCount;
                points[pointCount++].mPlace = corners[j];
            }
        }
        bool isKnown = false;
        for (j = 0; j < edgeCount; j++) {
            if ((found[0] == starts[j] && found[1] == ends[j])
                || (found[1] == starts[j] && found[0] == ends[j])) {
                if (found[1] == starts[j]) {
                    float height = heights[1];
                    heights[1] = heights[0];
                    heights[0] = height;
                }
                if (startHeights[j] < heights[0])
                    startHeights[j] = heights[0];
                if (endHeights[j] < heights[1])
                    endHeights[j] = heights[1];
                isKnown = true;
                break;
            }
        }
        if (!isKnown) {
            starts[edgeCount] = found[0];
            startHeights[edgeCount] = heights[0];
            ends[edgeCount] = found[1];
            endHeights[edgeCount] = heights[1];
            edgeCount++;
        }
    }

    // Puts the line that starts where one ends right after it.
    int* order = new ((cMemHeap*)0x100) int[edgeCount];
    for (i = 0; i < edgeCount; i++)
        order[i] = i;
    for (i = 0; i < edgeCount; i++) {
        int end = ends[order[i]];
        for (j = i + 1; j < edgeCount; j++) {
            int edge = order[j];
            if (ends[edge] == end) {
                int point = starts[edge];
                starts[edge] = ends[edge];
                ends[edge] = point;
                float height = startHeights[edge];
                startHeights[edge] = endHeights[edge];
                endHeights[edge] = height;
            }
            if (starts[edge] == end) {
                int next = order[j];
                order[j] = order[i + 1];
                order[i + 1] = next;
                break;
            }
        }
    }

    mWallCount = edgeCount;
    mWalls = new ((cMemHeap*)0) cBallparkWall[edgeCount];
    for (i = 0; i < mWallCount; i++) {
        COORD2 start = points[starts[order[i]]].mPlace;
        COORD2 end = points[ends[order[i]]].mPlace;
        mWalls[i].mStart = start;
        COORD2 side = Subtract(end, start);
        mWalls[i].mSide = side;
        COORD2 home = Negate(start);
        COORD2 normal = {-side.y, side.x};
        if (DotProduct(normal, home) < 0.0f)
            normal = Negate(normal);
        mWalls[i].mNormal = normal;
        mWalls[i].mStartHeight = startHeights[order[i]];
        mWalls[i].mEndHeight = endHeights[order[i]];
    }

    // Two neighbours that meet at more than 30 degrees must both face the field.
    for (i = 0; i < mWallCount; i++) {
        int next = (i + 1) % mWallCount;
        if (starts[order[next]] == ends[order[i]]) {
            COORD2 normal = Normalize(mWalls[i].mNormal);
            COORD2 nextNormal = Normalize(mWalls[next].mNormal);
            COORD2 middle = Add(mWalls[i].mStart, Scale(mWalls[i].mSide, 0.5f));
            COORD2 nextMiddle = Add(mWalls[next].mStart, Scale(mWalls[next].mSide, 0.5f));
            // Both have a length of 1 already.
            if (DotProduct(Normalize(normal), Normalize(nextNormal)) <= cosf(30.0f * (3.141593f / 180.0f))) {
                float front = DotProduct(normal, Subtract(nextMiddle, middle));
                float nextFront = DotProduct(nextNormal, Subtract(middle, nextMiddle));
                if (SignOrZero(front) != SignOrZero(nextFront))
                    ScaleBy(mWalls[next].mNormal, -1.0f);
            }
        }
    }
    delete[] order;
    delete[] endHeights;
    delete[] startHeights;
    delete[] ends;
    delete[] starts;
    delete[] points;

    // The foul poles are in the middle of their triangles. Their sums start from whatever the memory
    // held: nothing sets them to 0.
    int leftCount = 0;
    int rightCount = 0;
    mTriangleCount = colliders->mCount;
    mTriangles = new ((cMemHeap*)0) cBallparkTriangle[mTriangleCount];
    for (i = 0; i < mTriangleCount; i++) {
        mTriangles[i].mCorner = colliders->mTriangles[i].mCorners[0];
        mTriangles[i].mSides[0] =
            Subtract(colliders->mTriangles[i].mCorners[1], colliders->mTriangles[i].mCorners[0]);
        mTriangles[i].mSides[1] =
            Subtract(colliders->mTriangles[i].mCorners[2], colliders->mTriangles[i].mCorners[0]);
        mTriangles[i].mNormal = Normalize(CrossProduct(mTriangles[i].mSides[1], mTriangles[i].mSides[0]));
        int kind = colliders->mTriangles[i].mKind;
        if (kind == StadiumColliders::kKindNet) {
            mTriangles[i].mSurface = kTriangleNet;
        } else if (kind == StadiumColliders::kKindOther) {
            mTriangles[i].mSurface = kTriangleOther;
        } else if (kind == kTriangleFoulPole) {
            mTriangles[i].mSurface = kTriangleFoulPole;
            if (colliders->mTriangles[i].mCorners[0].x > 50.0f * 12.0f) {
                leftCount++;
                mLeftFoulPole.x += colliders->mTriangles[i].mCorners[0].x;
                mLeftFoulPole.x += colliders->mTriangles[i].mCorners[1].x;
                mLeftFoulPole.x += colliders->mTriangles[i].mCorners[2].x;
                mLeftFoulPole.y += colliders->mTriangles[i].mCorners[0].y;
                mLeftFoulPole.y += colliders->mTriangles[i].mCorners[1].y;
                mLeftFoulPole.y += colliders->mTriangles[i].mCorners[2].y;
                mLeftFoulPole.z += colliders->mTriangles[i].mCorners[0].z;
                mLeftFoulPole.z += colliders->mTriangles[i].mCorners[1].z;
                mLeftFoulPole.z += colliders->mTriangles[i].mCorners[2].z;
            } else {
                rightCount++;
                mRightFoulPole.x += colliders->mTriangles[i].mCorners[0].x;
                mRightFoulPole.x += colliders->mTriangles[i].mCorners[1].x;
                mRightFoulPole.x += colliders->mTriangles[i].mCorners[2].x;
                mRightFoulPole.y += colliders->mTriangles[i].mCorners[0].y;
                mRightFoulPole.y += colliders->mTriangles[i].mCorners[1].y;
                mRightFoulPole.y += colliders->mTriangles[i].mCorners[2].y;
                mRightFoulPole.z += colliders->mTriangles[i].mCorners[0].z;
                mRightFoulPole.z += colliders->mTriangles[i].mCorners[1].z;
                mRightFoulPole.z += colliders->mTriangles[i].mCorners[2].z;
            }
        } else if (kind == kTriangleLeftWall) {
            mTriangles[i].mSurface = kTriangleLeftWall;
        } else if (kind == kTriangleCenterWall) {
            mTriangles[i].mSurface = kTriangleCenterWall;
        } else if (kind == kTriangleRightWall) {
            mTriangles[i].mSurface = kTriangleRightWall;
        } else if (kind == kTriangleWood) {
            mTriangles[i].mSurface = kTriangleWood;
        } else if (kind == kTriangleTarget50) {
            mTriangles[i].mSurface = kTriangleTarget50;
        } else if (kind == kTriangleTarget100) {
            mTriangles[i].mSurface = kTriangleTarget100;
        } else if (kind == kTriangleTarget100B) {
            mTriangles[i].mSurface = kTriangleTarget100B;
        } else if (kind == kTriangleTarget200) {
            mTriangles[i].mSurface = kTriangleTarget200;
        } else if (kind == kTriangleTarget400) {
            mTriangles[i].mSurface = kTriangleTarget400;
        } else if (kind == kTriangleFence) {
            mTriangles[i].mSurface = kTriangleFence;
        } else if (kind == kTriangleMetal) {
            mTriangles[i].mSurface = kTriangleMetal;
        } else if (kind == kTriangleSecondFoulPole) {
            mTriangles[i].mSurface = kTriangleSecondFoulPole;
        } else {
            mTriangles[i].mSurface = kTriangleOther;
        }
    }
    if (leftCount) {
        float share = 1.0f / (leftCount * 3);
        mLeftFoulPole.x *= share;
        mLeftFoulPole.y *= share;
        mLeftFoulPole.z *= share;
    } else {
        mLeftFoulPole.z = mLeftFoulPole.y = mLeftFoulPole.x = kNoFoulPole;
    }
    if (rightCount) {
        float share = 1.0f / (rightCount * 3);
        mRightFoulPole.x *= share;
        mRightFoulPole.y *= share;
        mRightFoulPole.z *= share;
    } else {
        mRightFoulPole.z = mRightFoulPole.y = mRightFoulPole.x = kNoFoulPole;
    }
    Build();
}

// Frees what the constructor and Build made. The triangles are an array, but they are freed as one
// object, which is EA's mistake.
cBallparkGeometry::~cBallparkGeometry()
{
    DELETE_ARRAY_AND_CLEAR(mStrips[1])
    DELETE_ARRAY_AND_CLEAR(mStrips[0])
    DELETE_ARRAY_AND_CLEAR(mWalls)
    for (int i = 0; i < kBases; i++) {
        DELETE_ARRAY_AND_CLEAR(mBaseTriangles[i])
    }
    DELETE_AND_CLEAR(mTriangles)
}

// Casts a line at a triangle, for a ball of some radius.
inline int CastRayAtTriangle(const COORD3& from, const COORD3& direction,
                             const cBallparkTriangle& triangle, float radius, float* share,
                             COORD3* hit, COORD3* normal)
{
    COORD3 corner = triangle.mCorner;
    COORD3 side = triangle.mSides[0];
    COORD3 otherSide = triangle.mSides[1];
    COORD3 across = CrossProduct(direction, otherSide);
    float determinant = DotProduct(side, across);
    if (determinant > -0.00001f && determinant < 0.00001f)
        return 0;
    float inverse = 1.0f / determinant;
    COORD3 offset = Subtract(from, corner);
    float u = inverse * DotProduct(offset, across);
    if (u < 0.0f || u > 1.0f)
        return 0;
    COORD3 offsetAcross = CrossProduct(offset, side);
    float v = inverse * DotProduct(direction, offsetAcross);
    if (v < 0.0f || u + v > 1.0f)
        return 0;
    float time = inverse * DotProduct(otherSide, offsetAcross);
    if (time > 1.0f || time < 0.0f)
        return 0;
    time -= radius / Length(direction);
    *share = time;
    *hit = Add(from, Scale(direction, time));
    *normal = triangle.mNormal;
    return 1;
}

int cBallparkGeometry::CastRayAtBase(int base, const COORD3* from, const COORD3* to, float* share,
                                     COORD3* hit, COORD3* normal, float radius)
{
    // The line's two ends must not both be more than this far from the bag, 15 inches beyond its edge.
    const float reach = 7.5f + 15.0f;
    const COORD3& place = kBasePositions[base];
    float toOffset = place.x - to->x;
    float fromOffset = place.x - from->x;
    if (Abs(toOffset) > reach && Abs(fromOffset) > reach)
        return 0;
    float toOffsetZ = place.z - to->z;
    float fromOffsetZ = place.z - from->z;
    if (Abs(toOffsetZ) > reach && Abs(fromOffsetZ) > reach)
        return 0;
    bool isHit = false;
    COORD3 start = *from;
    COORD3 direction = Subtract(*to, *from);
    float best = 9999999.0f;
    COORD3 bestHit;
    COORD3 bestNormal;
    float time = 0.0f;
    COORD3 point;
    COORD3 facing;
    for (int i = 0; i < kBaseTriangles; i++) {
        if (CastRayAtTriangle(start, direction, mBaseTriangles[base][i], radius, &time, &point, &facing)) {
            isHit = true;
            if (time < best) {
                best = time;
                bestHit = point;
                bestNormal = facing;
            }
        }
    }
    if (isHit) {
        *share = best;
        *hit = bestHit;
        *normal = bestNormal;
        return 1;
    }
    return 0;
}

int cBallparkGeometry::CastRayAtBases(const COORD3* from, const COORD3* to, float radius, float* share,
                                      COORD3* hit, COORD3* normal)
{
    if (from->x < -5.0f && to->x < -5.0f)
        return 0;
    if (from->z < -5.0f && to->z < -5.0f)
        return 0;
    if (from->y > 5.0f && to->y > 5.0f)
        return 0;
    // Two feet to either side of the 90 feet from base to base. A line is left out only when it is
    // outside both ways at once.
    const float low = 88.0f * 12.0f;
    const float high = 92.0f * 12.0f;
    if (from->x < low && to->x < low && from->z < low && to->z < low)
        return 0;
    if (from->x > high && to->x > high && from->z > high && to->z > high)
        return 0;
    int isHit = CastRayAtBase(0, from, to, share, hit, normal, radius);
    if (!isHit)
        isHit = CastRayAtBase(1, from, to, share, hit, normal, radius);
    if (!isHit)
        isHit = CastRayAtBase(2, from, to, share, hit, normal, radius);
    return isHit;
}

// Goes over what is in some of the sectors.
class cSectorIterator {
public:
    void Clear() { mCount = 0; }
    void Add(cBallparkGeometry::cSector* sector) { mSectors[mCount++] = sector; }
    void Reset()
    {
        mItem = 0;
        mSector = 0;
    }
    int IsValid() { return mSector < mCount && mItem < mSectors[mSector]->mCount; }
    int GetItem() { return mSectors[mSector]->mItems[mItem]; }
    // Goes on to the next item. A sector without any ends it early: the ones after it are not looked at.
    void Next()
    {
        mItem++;
        if (!IsValid()) {
            mSector++;
            mItem = 0;
        }
    }

private:
    int mSector;                // 0x0
    int mItem;                  // 0x4
    int mCount;                 // 0x8
    cBallparkGeometry::cSector* mSectors[cBallparkGeometry::kSectors]; // 0xC
};

// Lists the walls in the sectors that a line passes.
inline void cBallparkGeometry::FindWalls(const COORD3& from, const COORD3& direction, cSectorIterator& iterator)
{
    int first = GetSector(from);
    int last = GetSector(Add(from, direction));
    OrderWrappedInterval(first, last, kSectors, &first, &last);
    iterator.Clear();
    for (int i = first; i <= last; i++)
        iterator.Add(GetWallSector(i));
    iterator.Reset();
}

// Lists the triangles in the sectors that a line passes.
inline void cBallparkGeometry::FindTriangles(const COORD3& from, const COORD3& direction, cSectorIterator& iterator)
{
    int first = GetSector(from);
    int last = GetSector(Add(from, direction));
    OrderWrappedInterval(first, last, kSectors, &first, &last);
    iterator.Clear();
    for (int i = first; i <= last; i++)
        iterator.Add(GetTriangleSector(i));
    iterator.Reset();
}

int cBallparkGeometry::CastRayAtTriangles(const COORD3* from, const COORD3* to, float radius, float* share,
                                          COORD3* hit, COORD3* normal)
{
    COORD3 start = *from;
    COORD3 direction = Subtract(*to, *from);
    cBallparkTriangle* triangle = 0; // set for each triangle before it is read
    cSectorIterator iterator;
    FindTriangles(start, direction, iterator);
    for (; iterator.IsValid(); iterator.Next()) {
        cBallparkTriangle& current = mTriangles[iterator.GetItem()];
        triangle = &current;
        if (CastRayAtTriangle(start, direction, current, radius, share, hit, normal)) {
            int surface = SURFACE_BODY;
            if (triangle->mSurface == kTriangleNet)
                surface = SURFACE_NET;
            else if (triangle->mSurface == kTriangleFoulPole)
                surface = SURFACE_FOUL_POLE;
            else if (triangle->mSurface == kTriangleLeftWall)
                surface = SURFACE_LEFT_WALL;
            else if (triangle->mSurface == kTriangleCenterWall)
                surface = SURFACE_CENTER_WALL;
            else if (triangle->mSurface == kTriangleRightWall)
                surface = SURFACE_RIGHT_WALL;
            else if (triangle->mSurface == kTriangleWood)
                surface = SURFACE_WOOD;
            else if (triangle->mSurface == kTriangleTarget50)
                surface = SURFACE_TARGET_50;
            else if (triangle->mSurface == kTriangleTarget100)
                surface = SURFACE_TARGET_100;
            else if (triangle->mSurface == kTriangleTarget100B)
                surface = SURFACE_TARGET_100_B;
            else if (triangle->mSurface == kTriangleTarget200)
                surface = SURFACE_TARGET_200;
            else if (triangle->mSurface == kTriangleTarget400)
                surface = SURFACE_TARGET_400;
            else if (triangle->mSurface == kTriangleFence)
                surface = SURFACE_FENCE;
            else if (triangle->mSurface == kTriangleMetal)
                surface = SURFACE_METAL;
            else if (triangle->mSurface == kTriangleSecondFoulPole)
                surface = SURFACE_SECOND_FOUL_POLE;
            return surface;
        }
    }
    return -1;
}

int cBallparkGeometry::CastRayAtWalls(const COORD3* from, const COORD3* to, float* share, COORD3* hit,
                                      COORD3* normal, int* isOver, float* heightOver, float radius)
{
    int result = -1;
    *isOver = 0;
    COORD2 start = {from->x, from->z};
    COORD2 end = {to->x, to->z};
    COORD2 line = Subtract(end, start);
    cSectorIterator iterator;
    FindWalls(*from, Subtract(*to, *from), iterator);
    for (; iterator.IsValid(); iterator.Next()) {
        const cBallparkWall& wall = mWalls[iterator.GetItem()];
        COORD2 wallStart = wall.mStart;
        COORD2 side = Negate(wall.mSide);
        COORD2 offset = Subtract(start, wallStart);
        float along = side.y * offset.x - side.x * offset.y;
        float determinant = line.y * side.x - line.x * side.y;
        if (determinant == 0.0f)
            continue;
        if (determinant > 0.0f) {
            if (along < 0.0f || along > determinant)
                continue;
        } else {
            if (along > 0.0f || along < determinant)
                continue;
        }
        float wallAlong = line.x * offset.y - line.y * offset.x;
        if (determinant > 0.0f) {
            if (wallAlong < 0.0f || wallAlong > determinant)
                continue;
        } else {
            if (wallAlong > 0.0f || wallAlong < determinant)
                continue;
        }
        float time = along / determinant;
        time -= radius / Length(Subtract(*to, *from));
        *share = time;
        *hit = Add(*from, Scale(Subtract(*to, *from), time));
        float height =
            wall.mStartHeight + (wall.mEndHeight - wall.mStartHeight) * wallAlong / determinant;
        if (hit->y < height) {
            COORD2 facing = Normalize(wall.mNormal);
            normal->x = facing.x;
            normal->y = 0.0f;
            normal->z = facing.y;
            *isOver = 0;
            result = 1;
            break;
        }
        *isOver = 1;
        *heightOver = hit->y - height;
    }
    return result;
}

// Only the start of each wall is measured to choose the nearest.
float cBallparkGeometry::FindNearestWallPoint(const COORD3* from, COORD3* nearest)
{
    float unused = -1.0f; // nothing reads it
    float distance = -1.0f;
    cSectorIterator iterator;
    // The place itself is passed as the direction, so the line ends at twice the place.
    FindWalls(*from, *from, iterator);
    for (; iterator.IsValid(); iterator.Next()) {
        const cBallparkWall& wall = mWalls[iterator.GetItem()];
        COORD3 start = gZeroCoord3;
        start.x = wall.mStart.x;
        start.z = wall.mStart.y;
        float startDistance = FlatLength(Subtract(start, *from));
        if (distance == -1.0f || startDistance < distance) {
            distance = startDistance;
            COORD3 wallStart = {wall.mStart.x, wall.mStartHeight, wall.mStart.y};
            COORD3 wallEnd = {wall.mStart.x + wall.mSide.x, wall.mEndHeight, wall.mStart.y + wall.mSide.y};
            *nearest = NearestPointOnSegment(wallStart, wallEnd, *from, 0.0f, 0.0f, 0);
        }
    }
    distance = FlatLength(Subtract(*nearest, *from));
    return distance;
}

// Reads shadow.dat.
StadiumShadow* ReadStadiumShadow(const char* text)
{
    unsigned int remaining = strlen(text);
    int count;
    ReadDelimitedIntInRange(&text, &remaining, &count, 0, 100000, '\n');
    StadiumShadow* shadow =
        (StadiumShadow*)new ((cMemHeap*)0) char[sizeof(int) + count * sizeof(StadiumShadow::Triangle)];
    shadow->mCount = count;
    for (int i = 0; i < shadow->mCount; ++i) {
        for (int corner = 0; corner < 3; ++corner) {
            ReadDelimitedFloat(&text, &remaining, &shadow->mTriangles[i].mCorners[corner].mPosition.x, ',');
            ReadDelimitedFloat(&text, &remaining, &shadow->mTriangles[i].mCorners[corner].mPosition.y, ',');
            ReadDelimitedFloat(&text, &remaining, &shadow->mTriangles[i].mCorners[corner].mPosition.z, '\n');
            ReadDelimitedIntInRange(&text, &remaining, &shadow->mTriangles[i].mCorners[corner].mColor, 0, -1, '\n');
        }
    }
    return shadow;
}

// Finds where two lines on the ground cross. Returns 0 when they do not. When one of them runs straight
// along z EA's answer is wrong: the end's z is added where the other line's z at x = 0 is needed.
int FindLineCrossing(const COORD3* start, const COORD3* end, const COORD3* otherStart, const COORD3* otherEnd,
                     COORD3* crossing)
{
    float slope;
    float height;
    float otherSlope;
    float otherHeight;
    float width = end->x - start->x;
    float otherWidth = otherEnd->x - otherStart->x;
    if (width == 0.0f) {
        if (otherWidth == 0.0f)
            return 0;
        otherSlope = (otherEnd->z - otherStart->z) / otherWidth;
        crossing->x = start->x;
        crossing->z = start->x * otherSlope + end->z;
        return 1;
    }
    if (otherWidth == 0.0f) {
        slope = (end->z - start->z) / width;
        crossing->x = otherStart->x;
        crossing->z = otherStart->x * slope + otherEnd->z;
        return 1;
    }
    slope = (end->z - start->z) / width;
    otherSlope = (otherEnd->z - otherStart->z) / otherWidth;
    if (slope == otherSlope)
        return 0;
    height = end->z - slope * end->x;
    otherHeight = otherEnd->z - otherSlope * otherEnd->x;
    float scale = 1.0f / (otherSlope - slope);
    crossing->x = (height - otherHeight) * scale;
    crossing->z = (otherSlope * height - slope * otherHeight) * scale;
    return 1;
}

// The color of the ballpark's shadow at a place in one of its triangles. The line from the first corner
// through the place meets the opposite side; the colors are blended along that side and then along the line.
static void BlendShadowColor(const COORD3* place, const StadiumShadow::Triangle* triangle, COORD4* color)
{
    COORD3 crossing;
    COORD3 ground = *place; // not used
    ground.y = 0.0f;
    COORD3 first = triangle->mCorners[0].mPosition;
    COORD3 second = triangle->mCorners[1].mPosition;
    COORD3 third = triangle->mCorners[2].mPosition;
    if (FindLineCrossing(&first, place, &second, &third, &crossing)) {
        COORD3 sideWay;
        COORD3 partWay;
        float share;
        float side;
        float line;
        float part;
        float red;
        float green;
        float blue;
        float reach;
        sideWay.x = third.x - second.x;
        sideWay.y = 0.0f;
        sideWay.z = third.z - second.z;
        side = FlatLength(sideWay);
        partWay.x = crossing.x - second.x;
        partWay.y = 0.0f;
        partWay.z = crossing.z - second.z;
        part = FlatLength(partWay);
        cFloatColor firstShade;
        cFloatColor secondShade;
        cFloatColor thirdShade;
        firstShade.SetBrga(triangle->mCorners[0].mColor);
        secondShade.SetBrga(triangle->mCorners[1].mColor);
        thirdShade.SetBrga(triangle->mCorners[2].mColor);
        COORD4 firstColor = firstShade.GetColor();
        COORD4 secondColor = secondShade.GetColor();
        COORD4 thirdColor = thirdShade.GetColor();
        COORD3 sideColor;
        share = part / side;
        red = thirdColor.x - secondColor.x;
        green = thirdColor.y - secondColor.y;
        blue = thirdColor.z - secondColor.z;
        sideColor.x = share * red + secondColor.x;
        sideColor.y = share * green + secondColor.y;
        sideColor.z = share * blue + secondColor.z;
        COORD3 lineWay;
        COORD3 reachWay;
        lineWay.x = crossing.x - first.x;
        lineWay.y = 0.0f;
        lineWay.z = crossing.z - first.z;
        line = FlatLength(lineWay);
        reachWay.x = place->x - first.x;
        reachWay.y = 0.0f;
        reachWay.z = place->z - first.z;
        reach = FlatLength(reachWay);
        share = reach / line;
        red = sideColor.x - firstColor.x;
        green = sideColor.y - firstColor.y;
        blue = sideColor.z - firstColor.z;
        color->x = share * red + firstColor.x;
        color->y = share * green + firstColor.y;
        color->z = share * blue + firstColor.z;
        color->w = 1.0f;
    }
}

// Whether a place lies in a triangle of the shadow: a line from it to the right crosses an odd number of sides.
int cShadowMap::IsInTriangle(const COORD3* place, const StadiumShadow::Triangle* triangle)
{
    int crossings = 0;
    float x[3];
    float z[3];
    float x0;
    float x1;
    float z0;
    float z1;
    COORD3 first = triangle->mCorners[0].mPosition;
    COORD3 second = triangle->mCorners[1].mPosition;
    COORD3 third = triangle->mCorners[2].mPosition;
    x[0] = first.x - place->x;
    x[1] = second.x - place->x;
    x[2] = third.x - place->x;
    z[0] = first.z - place->z;
    z[1] = second.z - place->z;
    z[2] = third.z - place->z;
    for (int i = 0, next = 1; i < 3; i++, next++) {
        if (next == 3)
            next = 0;
        z0 = z[i];
        z1 = z[next];
        if ((z0 < 0.0f && z1 >= 0.0f) || (z0 >= 0.0f && z1 < 0.0f)) {
            x0 = x[i];
            x1 = x[next];
            if (x0 >= 0.0f && x1 >= 0.0f)
                crossings++;
            else if ((x0 >= 0.0f || x1 >= 0.0f) && x1 - x0 != 0.0f && x0 - z0 * (x1 - x0) / (z1 - z0) > 0.0f)
                crossings++;
        }
    }
    bool isInside;
    if (crossings & 1)
        isInside = true;
    else
        isInside = false;
    return isInside;
}

// Whether a place lies outside the box around a triangle.
static inline int IsOutsideTriangle(const COORD3* place, const StadiumShadow::Triangle* triangle)
{
    COORD3 first = triangle->mCorners[0].mPosition;
    COORD3 second = triangle->mCorners[1].mPosition;
    COORD3 third = triangle->mCorners[2].mPosition;
    if (place->x < first.x && place->x < second.x && place->x < third.x)
        return 1;
    if (place->x > first.x && place->x > second.x && place->x > third.x)
        return 1;
    if (place->z < first.z && place->z < second.z && place->z < third.z)
        return 1;
    if (place->z > first.z && place->z > second.z && place->z > third.z)
        return 1;
    return 0;
}

// Finds the color of the shadow at a place. Returns 0 when the place is not in the shadow.
int cShadowMap::GetColor(const COORD3* place, COORD4* color)
{
    const StadiumShadow::Triangle* triangle = mShadow->mTriangles;
    for (int i = 0; i < mShadow->mCount; i++, triangle++) {
        if (!IsOutsideTriangle(place, triangle) && IsInTriangle(place, triangle)) {
            BlendShadowColor(place, triangle, color);
            return 1;
        }
    }
    return 0;
}

// Keeps the triangles that the reader returned.
cShadowMap::cShadowMap(StadiumShadow* shadow) : mShadow(shadow)
{
}

// Frees the triangles.
cShadowMap::~cShadowMap()
{
    DELETE_ARRAY_AND_CLEAR(mShadow);
}

// The names of the pictures in a uniform's file. The mirrored ones are made here.
const char* sPictureNames[cAssetTextureSet::kPictureCount] = {
    "aslv", "hat", "hlm1", "jerk", "jers", "jert", "jerf", "lace", "legb", "lega", "legc", "legd",
    "msk1", "msk2", "msk3", "hhlm", "shn1", "shoe", "slvl", "slvr", "wrbn", "chst", "llod", "bglt",
    "bglb", "merf", "merk", "mslv", "", "", "", "", "", "",
};
static const TextureSetClass gTextureSetClasses[12] = {
    { 0x40, 0x00 }, { 0x0C, 0x00 }, { 0x80, 0x00 }, { 0x20, 0x00 }, { 0x82, 0x00 }, { 0x88, 0x00 },
    { 0x48, 0x00 }, { 0x00, 0x00 }, { 0x08, 0x00 }, { 0x10, 0x00 }, { 0x28, 0x00 }, { 0x98, 0x00 },
};
enum { kTextureSetProfileCount = 431 };
static const TextureSetProfile gTextureSetProfiles[kTextureSetProfileCount] = {
    { 0, 0, 1, 0 }, { 0, 1, 1, 0 }, { 0, 2, 1, 0 }, { 0, 6, 2, 0 }, { 0, 7, 2, 0 }, { 0, 8, 128, 0 },
    { 0, 9, 128, 0 }, { 0, 10, 129, 2 }, { 0, 14, 0, 5 }, { 19, 0, 3, 0 }, { 19, 1, 3, 0 },
    { 19, 2, 3, 0 }, { 19, 3, 4, 0 }, { 19, 6, 5, 1 }, { 19, 7, 5, 1 }, { 19, 8, 6, 2 }, { 19, 9, 7, 2 },
    { 19, 10, 129, 5 }, { 19, 11, 129, 5 }, { 19, 14, 142, 5 }, { 24, 0, 8, 2 }, { 24, 1, 8, 2 },
    { 24, 2, 8, 0 }, { 24, 6, 9, 0 }, { 24, 7, 9, 0 }, { 24, 14, 129, 2 }, { 27, 0, 10, 0 },
    { 27, 1, 10, 2 }, { 27, 2, 11, 3 }, { 27, 3, 10, 2 }, { 27, 6, 12, 2 }, { 27, 7, 12, 2 },
    { 27, 8, 130, 5 }, { 27, 9, 130, 5 }, { 27, 14, 143, 5 }, { 6, 0, 13, 3 }, { 6, 1, 13, 0 },
    { 6, 2, 13, 3 }, { 6, 3, 13, 3 }, { 6, 6, 5, 1 }, { 6, 7, 14, 1 }, { 6, 8, 15, 4 }, { 6, 9, 15, 4 },
    { 6, 10, 129, 5 }, { 6, 14, 15, 5 }, { 8, 0, 16, 2 }, { 8, 1, 16, 2 }, { 8, 2, 16, 3 },
    { 8, 3, 16, 2 }, { 8, 6, 17, 5 }, { 8, 7, 17, 5 }, { 8, 8, 128, 0 }, { 8, 9, 128, 0 },
    { 8, 14, 144, 5 }, { 10, 0, 18, 2 }, { 10, 1, 18, 0 }, { 10, 6, 19, 1 }, { 10, 7, 19, 1 },
    { 10, 9, 132, 5 }, { 10, 14, 145, 5 }, { 13, 0, 20, 0 }, { 13, 1, 21, 0 }, { 13, 2, 20, 0 },
    { 13, 3, 22, 0 }, { 13, 6, 23, 0 }, { 13, 7, 23, 0 }, { 13, 8, 133, 5 }, { 13, 9, 133, 5 },
    { 13, 14, 144, 0 }, { 16, 0, 24, 0 }, { 16, 1, 24, 0 }, { 16, 2, 24, 0 }, { 16, 3, 25, 0 },
    { 16, 6, 26, 1 }, { 16, 7, 26, 1 }, { 16, 8, 27, 6 }, { 16, 9, 27, 6 }, { 16, 10, 131, 5 },
    { 16, 11, 131, 5 }, { 16, 14, 0, 5 }, { 3, 0, 28, 0 }, { 3, 1, 28, 0 }, { 3, 2, 28, 0 },
    { 3, 6, 4, 0 }, { 3, 7, 29, 0 }, { 3, 10, 134, 5 }, { 3, 14, 144, 5 }, { 4, 0, 30, 5 },
    { 4, 1, 30, 2 }, { 4, 2, 31, 5 }, { 4, 6, 19, 1 }, { 4, 7, 32, 1 }, { 4, 8, 129, 1 },
    { 4, 9, 135, 1 }, { 4, 10, 129, 1 }, { 4, 14, 146, 2 }, { 4, 15, 155, 2 }, { 18, 0, 33, 5 },
    { 18, 1, 33, 5 }, { 18, 6, 26, 1 }, { 18, 7, 26, 1 }, { 18, 8, 129, 1 }, { 18, 9, 129, 1 },
    { 18, 14, 0, 5 }, { 26, 0, 34, 0 }, { 26, 1, 34, 0 }, { 26, 2, 34, 3 }, { 26, 3, 35, 0 },
    { 26, 6, 136, 2 }, { 26, 7, 136, 2 }, { 26, 14, 0, 2 }, { 28, 0, 35, 2 }, { 28, 1, 36, 2 },
    { 28, 2, 37, 2 }, { 28, 6, 39, 2 }, { 28, 7, 39, 2 }, { 28, 10, 129, 6 }, { 28, 14, 0, 5 },
    { 1, 0, 40, 2 }, { 1, 1, 36, 2 }, { 1, 2, 41, 2 }, { 1, 3, 42, 2 }, { 1, 6, 136, 0 },
    { 1, 7, 130, 0 }, { 1, 14, 147, 2 }, { 9, 0, 43, 0 }, { 9, 1, 44, 0 }, { 9, 2, 43, 3 },
    { 9, 3, 43, 0 }, { 9, 6, 81, 2 }, { 9, 7, 81, 2 }, { 9, 10, 81, 2 }, { 9, 14, 148, 2 },
    { 14, 0, 45, 6 }, { 14, 1, 45, 6 }, { 14, 2, 45, 6 }, { 14, 8, 137, 5 }, { 14, 9, 137, 5 },
    { 14, 10, 137, 5 }, { 14, 14, 149, 6 }, { 22, 0, 48, 2 }, { 22, 1, 48, 2 }, { 22, 2, 48, 2 },
    { 22, 6, 49, 5 }, { 22, 7, 49, 2 }, { 22, 10, 138, 0 }, { 22, 14, 4, 2 }, { 23, 0, 44, 5 },
    { 23, 1, 14, 2 }, { 23, 6, 50, 5 }, { 23, 7, 51, 5 }, { 23, 8, 129, 1 }, { 23, 9, 129, 1 },
    { 23, 10, 129, 1 }, { 23, 11, 81, 0 }, { 23, 14, 150, 2 }, { 5, 0, 52, 2 }, { 5, 1, 53, 0 },
    { 5, 2, 52, 2 }, { 5, 6, 54, 8 }, { 5, 7, 54, 8 }, { 5, 8, 139, 2 }, { 5, 9, 139, 0 },
    { 5, 14, 0, 2 }, { 7, 0, 55, 3 }, { 7, 1, 56, 0 }, { 7, 2, 57, 3 }, { 7, 6, 58, 3 }, { 7, 7, 58, 0 },
    { 7, 10, 129, 0 }, { 7, 14, 0, 2 }, { 12, 0, 22, 0 }, { 12, 1, 22, 0 }, { 12, 2, 22, 0 },
    { 12, 3, 22, 0 }, { 12, 6, 59, 2 }, { 12, 7, 60, 2 }, { 12, 8, 129, 5 }, { 12, 9, 129, 5 },
    { 12, 14, 150, 2 }, { 15, 0, 61, 0 }, { 15, 1, 61, 0 }, { 15, 2, 62, 0 }, { 15, 6, 9, 6 },
    { 15, 7, 9, 6 }, { 15, 8, 128, 2 }, { 15, 9, 128, 2 }, { 15, 10, 129, 5 }, { 15, 11, 129, 10 },
    { 15, 12, 129, 5 }, { 15, 13, 128, 5 }, { 15, 14, 0, 2 }, { 21, 0, 63, 0 }, { 21, 1, 63, 0 },
    { 21, 2, 63, 0 }, { 21, 3, 63, 0 }, { 21, 6, 19, 1 }, { 21, 7, 19, 1 }, { 21, 8, 64, 0 },
    { 21, 9, 65, 0 }, { 21, 10, 140, 0 }, { 21, 14, 150, 2 }, { 25, 0, 66, 0 }, { 25, 1, 66, 0 },
    { 25, 6, 67, 5 }, { 25, 7, 68, 5 }, { 25, 9, 141, 9 }, { 25, 14, 0, 2 }, { 2, 0, 69, 2 },
    { 2, 1, 70, 2 }, { 2, 2, 0, 2 }, { 2, 6, 71, 6 }, { 2, 7, 71, 6 }, { 2, 8, 129, 1 },
    { 2, 9, 129, 1 }, { 2, 10, 151, 6 }, { 2, 14, 152, 2 }, { 11, 0, 72, 0 }, { 11, 1, 73, 0 },
    { 11, 2, 74, 2 }, { 11, 3, 22, 2 }, { 11, 8, 81, 0 }, { 11, 9, 81, 0 }, { 11, 10, 81, 0 },
    { 11, 11, 81, 2 }, { 11, 14, 0, 2 }, { 29, 0, 75, 0 }, { 29, 1, 75, 0 }, { 29, 6, 76, 3 },
    { 29, 7, 76, 3 }, { 29, 8, 75, 0 }, { 29, 9, 75, 0 }, { 29, 14, 153, 2 }, { 17, 0, 77, 0 },
    { 17, 1, 44, 0 }, { 17, 2, 78, 0 }, { 17, 3, 44, 0 }, { 17, 6, 10, 0 }, { 17, 7, 10, 0 },
    { 17, 10, 156, 0 }, { 17, 14, 4, 0 }, { 20, 0, 79, 9 }, { 20, 1, 79, 9 }, { 20, 6, 80, 3 },
    { 20, 7, 80, 3 }, { 20, 10, 129, 3 }, { 20, 14, 154, 2 }, { 30, 0, 14, 0 }, { 31, 0, 81, 0 },
    { 56, 0, 82, 5 }, { 56, 1, 82, 5 }, { 61, 0, 83, 5 }, { 61, 1, 83, 5 }, { 52, 0, 84, 2 },
    { 52, 1, 84, 2 }, { 49, 0, 85, 6 }, { 49, 1, 85, 6 }, { 50, 0, 86, 6 }, { 50, 1, 86, 5 },
    { 40, 0, 87, 5 }, { 40, 1, 87, 5 }, { 34, 0, 88, 5 }, { 34, 1, 88, 6 }, { 42, 0, 85, 0 },
    { 42, 1, 36, 0 }, { 33, 0, 89, 2 }, { 33, 1, 78, 2 }, { 35, 0, 90, 2 }, { 35, 1, 90, 2 },
    { 60, 0, 91, 5 }, { 60, 1, 91, 5 }, { 32, 0, 29, 10 }, { 32, 1, 29, 6 }, { 45, 0, 92, 6 },
    { 45, 1, 92, 6 }, { 48, 0, 93, 6 }, { 48, 1, 93, 6 }, { 41, 0, 94, 5 }, { 41, 1, 85, 6 },
    { 39, 0, 21, 6 }, { 39, 1, 36, 6 }, { 53, 0, 65, 6 }, { 53, 1, 65, 6 }, { 54, 0, 95, 5 },
    { 54, 1, 95, 5 }, { 46, 0, 96, 0 }, { 46, 1, 83, 0 }, { 36, 0, 97, 5 }, { 36, 1, 97, 5 },
    { 55, 0, 85, 0 }, { 55, 1, 85, 6 }, { 57, 0, 98, 0 }, { 57, 1, 98, 0 }, { 44, 0, 99, 6 },
    { 44, 1, 99, 6 }, { 51, 0, 100, 2 }, { 51, 1, 42, 2 }, { 38, 0, 101, 5 }, { 38, 1, 101, 5 },
    { 59, 0, 102, 5 }, { 59, 1, 102, 5 }, { 43, 0, 103, 6 }, { 43, 1, 104, 6 }, { 37, 0, 105, 10 },
    { 37, 1, 105, 10 }, { 47, 0, 85, 5 }, { 47, 1, 85, 5 }, { 58, 0, 102, 5 }, { 58, 1, 102, 5 },
    { 64, 0, 106, 6 }, { 64, 1, 106, 6 }, { 86, 0, 107, 0 }, { 86, 1, 107, 0 }, { 77, 0, 84, 5 },
    { 77, 1, 84, 5 }, { 67, 0, 85, 6 }, { 67, 1, 85, 6 }, { 83, 0, 108, 5 }, { 83, 1, 109, 5 },
    { 90, 0, 110, 6 }, { 90, 1, 110, 6 }, { 66, 0, 99, 6 }, { 66, 1, 99, 6 }, { 69, 0, 111, 3 },
    { 69, 1, 111, 6 }, { 62, 0, 112, 0 }, { 62, 1, 101, 0 }, { 89, 0, 85, 0 }, { 89, 1, 85, 0 },
    { 71, 0, 101, 5 }, { 71, 1, 101, 5 }, { 68, 0, 85, 6 }, { 68, 1, 113, 6 }, { 70, 0, 114, 6 },
    { 70, 1, 114, 3 }, { 91, 0, 99, 6 }, { 91, 1, 99, 6 }, { 75, 0, 115, 5 }, { 75, 1, 115, 5 },
    { 74, 0, 116, 6 }, { 74, 1, 117, 6 }, { 80, 0, 83, 6 }, { 80, 1, 83, 6 }, { 73, 0, 85, 6 },
    { 73, 1, 85, 6 }, { 65, 0, 118, 2 }, { 65, 1, 118, 6 }, { 88, 0, 119, 5 }, { 88, 1, 119, 5 },
    { 76, 0, 120, 6 }, { 76, 1, 121, 5 }, { 84, 0, 79, 11 }, { 84, 1, 79, 11 }, { 63, 0, 101, 6 },
    { 63, 1, 101, 6 }, { 78, 0, 122, 5 }, { 78, 1, 122, 6 }, { 82, 0, 13, 6 }, { 82, 1, 13, 6 },
    { 85, 0, 99, 0 }, { 85, 1, 99, 6 }, { 87, 0, 123, 0 }, { 87, 1, 123, 0 }, { 81, 0, 124, 0 },
    { 81, 1, 124, 0 }, { 72, 0, 83, 2 }, { 72, 1, 83, 2 }, { 79, 0, 125, 5 }, { 79, 1, 125, 5 },
    { 122, 0, 126, 1 }, { 123, 0, 127, 2 }, { 92, 0, 0, 0 }, { 92, 1, 0, 0 }, { 93, 0, 0, 0 },
    { 93, 1, 0, 0 }, { 94, 0, 0, 6 }, { 94, 1, 0, 6 }, { 95, 0, 0, 0 }, { 95, 1, 0, 0 }, { 96, 0, 0, 0 },
    { 96, 1, 0, 0 }, { 97, 0, 0, 0 }, { 97, 1, 0, 0 }, { 98, 0, 0, 6 }, { 98, 1, 0, 5 }, { 99, 0, 0, 0 },
    { 99, 1, 0, 0 }, { 100, 0, 0, 0 }, { 100, 1, 0, 0 }, { 101, 0, 0, 6 }, { 101, 1, 0, 6 },
    { 102, 0, 0, 6 }, { 102, 1, 0, 6 }, { 103, 0, 0, 0 }, { 103, 1, 0, 0 }, { 104, 0, 0, 0 },
    { 104, 1, 0, 0 }, { 105, 0, 0, 6 }, { 105, 1, 0, 6 }, { 106, 0, 0, 0 }, { 106, 1, 0, 0 },
    { 107, 0, 0, 0 }, { 107, 1, 0, 0 }, { 108, 0, 0, 6 }, { 108, 1, 0, 6 }, { 109, 0, 0, 6 },
    { 109, 1, 0, 6 }, { 110, 0, 0, 6 }, { 110, 1, 0, 6 }, { 111, 0, 0, 0 }, { 111, 1, 0, 0 },
    { 112, 0, 0, 0 }, { 112, 1, 0, 0 }, { 113, 0, 0, 5 }, { 113, 1, 0, 6 }, { 114, 0, 0, 0 },
    { 114, 1, 0, 0 }, { 115, 0, 0, 6 }, { 115, 1, 0, 6 }, { 116, 0, 0, 6 }, { 116, 1, 0, 6 },
    { 117, 0, 0, 0 }, { 117, 1, 0, 0 }, { 118, 0, 0, 6 }, { 118, 1, 0, 6 }, { 119, 0, 0, 6 },
    { 119, 1, 0, 6 }, { 120, 0, 0, 0 }, { 120, 1, 0, 0 }, { 121, 0, 0, 6 }, { 121, 1, 0, 6 },
};

// Start with no owned buffers and install the texture set's default profile.
cAssetTextureSet::cAssetTextureSet()
    : mArchive(0), mPrimaryBuffer(0), mAlternateBuffer(0), mUnk98(0), mVariantKey(16),
      mYear(2004), mIsMinorLeague(0), mIsMajorLeague(0)
{
    for (int index = 0; index < kPictureCount; ++index) {
        mTextures[index] = 0;
    }
    Reset();
}

// Release the archive and the set's derived slots when the set goes away.
cAssetTextureSet::~cAssetTextureSet()
{
    Reset();
}

// Release the owned textures and buffers, then install the default profile.
void cAssetTextureSet::Reset()
{
    ReleaseDerivedTextures();
    for (int index = 0; index < kPictureCount; ++index) {
        mTextures[index] = 0;
    }
    if (mArchive) {
        ReleaseResourceArchiveBuffer(mArchive, mArchiveId);
        mArchive = 0;
    }
    if (mAlternateBuffer) {
        ::operator delete(mAlternateBuffer);
        mAlternateBuffer = 0;
    }
    if (mPrimaryBuffer) {
        ::operator delete(mPrimaryBuffer);
        mPrimaryBuffer = 0;
    }
    mVariantKey = 16;
    mProfile.Set(124, mVariantKey, 0, 2);
}

// A texture slot is filled from a SHAPEFILE and used by SetTexture.
SHAPE* cAssetTextureSet::GetTexture(int index)
{
    return mTextures[index];
}

// Replace the owned buffers and cache the keys and profile for the new source.
void cAssetTextureSet::Bind(const TextureSetSource* source)
{
    if (mPrimaryBuffer != 0 || mAlternateBuffer != 0 || mArchive != 0) {
        Reset();
    }
    SetYear(source);
    LoadTextures(source, 0);
    LoadFonts(source);
    mSourceKey = source->mSourceKey;
    mVariantKey = source->mVariantKey;
    mSource = *source;
    UpdateProfile();
}

// Clear an existing archive before loading the dedicated fallback bank.
void cAssetTextureSet::LoadFallback(int isCooperstown)
{
    if (mArchive)
        Reset();
    LoadTextures(0, isCooperstown);
}

// The year that a uniform is from. The current ones are from 2004. The old ones are listed in the order of
// the leagues and divisions of the clubs. The Brewers' tenth is asked about after the ones that follow it.
void cAssetTextureSet::SetYear(const TextureSetSource* source)
{
    int uniform = source->mVariantKey;
    int team = source->mSourceKey;
    mYear = 2004;
    if (uniform == 6 || uniform == 7) {
        switch (team) {
        case TEAMID_ANAHEIM:
            mYear = 1986;
            break;
        case TEAMID_OAKLAND:
            mYear = 1921;
            break;
        case TEAMID_SEATTLE:
            mYear = 1981;
            break;
        case TEAMID_TEXAS:
            mYear = 1976;
            break;
        case TEAMID_CHI_WHITE_SOX:
            mYear = 1919;
            break;
        case TEAMID_CLEVELAND:
            mYear = 1975;
            break;
        case TEAMID_DETROIT:
            mYear = 1906;
            break;
        case TEAMID_KANSAS_CITY:
            mYear = 1985;
            break;
        case TEAMID_MINNESOTA:
            mYear = 1913;
            break;
        case TEAMID_BALTIMORE:
            mYear = 1971;
            break;
        case TEAMID_BOSTON:
            mYear = 1903;
            break;
        case TEAMID_NY_YANKEES:
            mYear = 1927;
            break;
        case TEAMID_TORONTO:
            mYear = 1992;
            break;
        case TEAMID_SAN_DIEGO:
            mYear = 1984;
            break;
        case TEAMID_SAN_FRANCISCO:
            mYear = 1954;
            break;
        case TEAMID_CHI_CUBS:
            mYear = 1954;
            break;
        case TEAMID_CINCINNATI:
            mYear = 1970;
            break;
        case TEAMID_HOUSTON:
            mYear = 1986;
            break;
        case TEAMID_MILWAUKEE:
            mYear = 1982;
            break;
        case TEAMID_PITTSBURGH:
            mYear = 1916;
            break;
        case TEAMID_ST_LOUIS:
            mYear = 1934;
            break;
        case TEAMID_ATLANTA:
            mYear = 1974;
            break;
        case TEAMID_WASHINGTON:
            mYear = 1981;
            break;
        case TEAMID_NY_METS:
            mYear = 1986;
            break;
        case TEAMID_PHILADELPHIA:
            mYear = 1980;
            break;
        case TEAMID_TAMPA_BAY:
            mYear = 1998;
            break;
        case TEAMID_ARIZONA:
            mYear = 2000;
            break;
        case TEAMID_COLORADO:
            mYear = 1993;
            break;
        }
    } else if (uniform == 8 || uniform == 9) {
        switch (team) {
        case TEAMID_ANAHEIM:
            mYear = 2001;
            break;
        case TEAMID_OAKLAND:
            mYear = 1972;
            break;
        case TEAMID_TEXAS:
            mYear = 1983;
            break;
        case TEAMID_CHI_WHITE_SOX:
            mYear = 1983;
            break;
        case TEAMID_CLEVELAND:
            mYear = 1989;
            break;
        case TEAMID_DETROIT:
            mYear = 1972;
            break;
        case TEAMID_KANSAS_CITY:
            mYear = 1983;
            break;
        case TEAMID_BOSTON:
            mYear = 1908;
            break;
        case TEAMID_NY_YANKEES:
            mYear = 1903;
            break;
        case TEAMID_LOS_ANGELES:
            mYear = 1944;
            break;
        case TEAMID_SAN_FRANCISCO:
            mYear = 1916;
            break;
        case TEAMID_PITTSBURGH:
            mYear = 1979;
            break;
        case TEAMID_ST_LOUIS:
            mYear = 1979;
            break;
        case TEAMID_CHI_CUBS:
            mYear = 1978;
            break;
        case TEAMID_WASHINGTON:
            mYear = 2004; // as it is already
            break;
        case TEAMID_FLORIDA:
            mYear = 1993;
            break;
        case TEAMID_HOUSTON:
            mYear = 1962;
            break;
        case TEAMID_MILWAUKEE:
            mYear = 1994;
            break;
        case TEAMID_ATLANTA:
            mYear = 1929;
            break;
        case TEAMID_MINNESOTA:
            mYear = 1977;
            break;
        }
    } else if (uniform >= 10 && uniform <= 13) {
        if (team == TEAMID_ATLANTA && uniform == 10)
            mYear = 1981;
        if (team == TEAMID_ANAHEIM && uniform == 10)
            mYear = 2001;
        if (team == TEAMID_MILWAUKEE && uniform == 11)
            mYear = 1969;
        if (team == TEAMID_MILWAUKEE && uniform == 12)
            mYear = 1969;
        if (team == TEAMID_MILWAUKEE && uniform == 13)
            mYear = 1969;
        if (team == TEAMID_OAKLAND && uniform == 10)
            mYear = 1955;
        if (team == TEAMID_OAKLAND && uniform == 11)
            mYear = 1955;
        if (team == TEAMID_MINNESOTA && uniform == 10)
            mYear = 1960;
        if (team == TEAMID_MINNESOTA && uniform == 11)
            mYear = 1955;
        if (team == TEAMID_CHI_WHITE_SOX && uniform == 10)
            mYear = 1980;
        if (team == TEAMID_BALTIMORE && uniform == 10)
            mYear = 1953;
        if (team == TEAMID_BOSTON && uniform == 10)
            mYear = 1908;
        if (team == TEAMID_BOSTON && uniform == 11)
            mYear = 2004; // as it is already
        if (team == TEAMID_TORONTO && uniform == 10)
            mYear = 2001;
        if (team == TEAMID_COLORADO && uniform == 10)
            mYear = 1993;
        if (team == TEAMID_LOS_ANGELES && uniform == 10)
            mYear = 1944;
        if (team == TEAMID_SAN_DIEGO && uniform == 10)
            mYear = 2000;
        if (team == TEAMID_SAN_FRANCISCO && uniform == 10)
            mYear = 1916;
        if (team == TEAMID_SAN_FRANCISCO && uniform == 11)
            mYear = 1982;
        if (team == TEAMID_CINCINNATI && uniform == 10)
            mYear = 1985;
        if (team == TEAMID_MILWAUKEE && uniform == 10)
            mYear = 1994;
        if (team == TEAMID_PITTSBURGH && uniform == 10)
            mYear = 1979;
        if (team == TEAMID_FLORIDA && uniform == 10)
            mYear = 1993;
        if (team == TEAMID_FLORIDA && uniform == 11)
            mYear = 1993;
        if (team == TEAMID_NY_METS && uniform == 10)
            mYear = 1983;
        if (team == TEAMID_PHILADELPHIA && uniform == 10)
            mYear = 1989;
    } else if (uniform == 15) {
        if (team == TEAMID_BOSTON)
            mYear = 2004; // as it is already
    } else if (team == ALL_STARS_AWAY)
        mYear = 1940;
}

// Loads the pictures of a uniform, or of the umpires when there is none. A uniform whose file isn't on the disc
// is replaced by the club's first one.
void cAssetTextureSet::LoadTextures(const TextureSetSource* source, int isCooperstown)
{
    char name[64];
    if (source)
        source->GetUniformFileName(name);
    else if (isCooperstown)
        sprintf(name, "umpirec.%s", "gsh");
    else
        sprintf(name, "umpire.%s", "gsh");
    mArchiveId = 14;
    if (!ResourceFileExists(name, 0)) {
        mArchive = 0;
        name[4] = 'a';
        if (ResourceFileExists(name, 0))
            mArchive = (SHAPEFILE*)LoadPackedResourceFile(name, 0x400);
    } else
        mArchive = (SHAPEFILE*)LoadPackedResourceFile(name, 0x400);
    for (int i = 0; i < kPictureCount; i++) {
        if (mArchive && *sPictureNames[i])
            mTextures[i] = SHAPE_find(mArchive, sPictureNames[i]);
        else
            mTextures[i] = 0;
    }
    if (source) {
        mIsMinorLeague = GetTeamLeague(source->mSourceKey) != kTeamLevelMajor;
        mIsMajorLeague = IsMajorLeagueTeam(source->mSourceKey);
        MirrorTextures();
    } else {
        mYear = isCooperstown ? 1940 : 2004;
        mIsMinorLeague = 0;
        mIsMajorLeague = 0;
    }
}

// Loads the letters and numbers for the back of a uniform. Some uniforms have a second set of them.
void cAssetTextureSet::LoadFonts(const TextureSetSource* source)
{
    char name[64];
    source->GetFontFileName(name);
    if (!ResourceFileExists(name, 0)) {
        mPrimaryBuffer = 0;
        name[4] = 'a';
        if (ResourceFileExists(name, 0))
            mPrimaryBuffer = LoadPackedResourceFile(name, 0x400);
    } else
        mPrimaryBuffer = LoadPackedResourceFile(name, 0x400);
    if (mPrimaryBuffer && HasSecondFont(source)) {
        name[0] = 'a';
        mAlternateBuffer = LoadPackedResourceFile(name, 0x400);
        mUnk98 = 1;
    } else {
        mAlternateBuffer = 0;
        mUnk98 = 0;
    }
}

// Select the alternate source buffer using the active keys.
bool cAssetTextureSet::UsesAlternateSourceBuffer()
{
    TextureSetSource source;
    source.mSourceKey = mSourceKey;
    source.mVariantKey = mVariantKey;
    return HasSecondFont(&source);
}

// Whether a uniform has a second set of letters and numbers. The minor league clubs that have one are
// given by their numbers. Club 74 is asked about twice.
bool cAssetTextureSet::HasSecondFont(const TextureSetSource* source)
{
    if (source->mSourceKey == TEAMID_MINNESOTA && source->mVariantKey == 2)
        return true;
    if (source->mSourceKey == TEAMID_HOUSTON && source->mVariantKey == 0)
        return true;
    if (source->mSourceKey == TEAMID_HOUSTON && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == TEAMID_HOUSTON && source->mVariantKey == 2)
        return true;
    if (source->mSourceKey == TEAMID_HOUSTON && source->mVariantKey == 3)
        return true;
    if (source->mSourceKey == TEAMID_LOS_ANGELES && source->mVariantKey == 0)
        return true;
    if (source->mSourceKey == TEAMID_LOS_ANGELES && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == TEAMID_LOS_ANGELES && source->mVariantKey == 14)
        return true;
    if (source->mSourceKey == TEAMID_LOS_ANGELES && source->mVariantKey == 2)
        return true;
    if (source->mSourceKey == TEAMID_ANAHEIM && source->mVariantKey == 8)
        return true;
    if (source->mSourceKey == TEAMID_ANAHEIM && source->mVariantKey == 9)
        return true;
    if (source->mSourceKey == TEAMID_CLEVELAND && source->mVariantKey == 8)
        return true;
    if (source->mSourceKey == TEAMID_CLEVELAND && source->mVariantKey == 9)
        return true;
    if (source->mSourceKey == 40 && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == 41 && source->mVariantKey == 0)
        return true;
    if (source->mSourceKey == 41 && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == 74 && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == 63 && source->mVariantKey == 0)
        return true;
    if (source->mSourceKey == 63 && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == 74 && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == 90 && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == 120 && source->mVariantKey == 0)
        return true;
    if (source->mSourceKey == 120 && source->mVariantKey == 1)
        return true;
    if (source->mSourceKey == 118 && source->mVariantKey == 0)
        return true;
    if (source->mSourceKey == 118 && source->mVariantKey == 1)
        return true;
    return false;
}

// Select the DXT1 block path for compressed shapes.
int GetDxt1StorageMode(const SHAPE* shape)
{
    if (shape->type != GSH_DXT1) {
        return 2;
    }
    return 0;
}

// Exchanges two selectors.
#define SWAP_SELECTORS(a, b)     \
    {                            \
        unsigned int saved = (a); \
        (a) = (b);               \
        (b) = saved;             \
    }

// Reverse each selector row, leaving the endpoints in place.
void FlipDxt1Block(Dxt1Block* block)
{
    SWAP_SELECTORS(block->mRow0Selector0, block->mRow0Selector3);
    SWAP_SELECTORS(block->mRow0Selector1, block->mRow0Selector2);
    SWAP_SELECTORS(block->mRow1Selector0, block->mRow1Selector3);
    SWAP_SELECTORS(block->mRow1Selector1, block->mRow1Selector2);
    SWAP_SELECTORS(block->mRow2Selector0, block->mRow2Selector3);
    SWAP_SELECTORS(block->mRow2Selector1, block->mRow2Selector2);
    SWAP_SELECTORS(block->mRow3Selector0, block->mRow3Selector3);
    SWAP_SELECTORS(block->mRow3Selector1, block->mRow3Selector2);
}

// Flip the blocks, then exchange the left and right block of each tile row.
void FlipDxt1Tile(Dxt1Tile* tile)
{
    Dxt1Block& topLeft = tile->mBlocks[0];
    Dxt1Block& topRight = tile->mBlocks[1];
    Dxt1Block& bottomLeft = tile->mBlocks[2];
    Dxt1Block& bottomRight = tile->mBlocks[3];
    FlipDxt1Block(&topLeft);
    FlipDxt1Block(&topRight);
    FlipDxt1Block(&bottomLeft);
    FlipDxt1Block(&bottomRight);
    const Dxt1Block savedTopLeft = topLeft;
    const Dxt1Block savedTopRight = topRight;
    const Dxt1Block savedBottomLeft = bottomLeft;
    const Dxt1Block savedBottomRight = bottomRight;
    topLeft = savedTopRight;
    topRight = savedTopLeft;
    bottomLeft = savedBottomRight;
    bottomRight = savedBottomLeft;
}

// Swap two complete compressed tiles with a scratch tile.
void SwapDxt1Tiles(Dxt1Tile* first, Dxt1Tile* second)
{
    Dxt1Tile saved;
    MEM_copy(&saved, first, sizeof(saved));
    MEM_copy(first, second, sizeof(saved));
    MEM_copy(second, &saved, sizeof(saved));
}

// Flips a part of a picture from left to right: height rows from firstRow on, and width columns with
// centerColumn in their middle. Pictures without blocks are flipped around the middle of that column. With
// an even width that moves the picture one column to the right and leaves the outermost ones as they were,
// which is EA's mistake.
static void FlipShape(SHAPE* shape, int width, int height, int depth, int centerColumn, int firstRow)
{
    if (depth == 15)
        depth = 16;
    int half = (width - 1) / 2;
    switch (depth) {
    case 0: // the same as a depth that isn't listed
        break;
    case 4:
        if (GetDxt1StorageMode(shape) == 0) {
            Dxt1Tile* tiles = (Dxt1Tile*)INLINESHAPE_data(shape);
            int tilesPerRow = shape->width / 8;
            int columns = width / 8;
            unsigned char isOdd = (columns & 1) != 0;
            int skipped = 0;
            if (isOdd)
                skipped = 1;
            int rows = height / 8;
            int first = firstRow / 8;
            int center = centerColumn / 8;
            for (int row = first; row < first + rows; row++) {
                for (int i = 0; i < columns / 2; i++) {
                    Dxt1Tile* left = &tiles[row * tilesPerRow - 1 + (center - i)];
                    Dxt1Tile* right = &tiles[row * tilesPerRow + (center + i + skipped)];
                    FlipDxt1Tile(left);
                    FlipDxt1Tile(right);
                    SwapDxt1Tiles(left, right);
                }
                if (isOdd)
                    FlipDxt1Tile(&tiles[row * tilesPerRow + center]);
            }
        }
        break;
    case 8: {
        int mode = GetDxt1StorageMode(shape);
        if (mode == 0)
            break;
        if (mode == 1) { // which GetDxt1StorageMode never returns
            for (int row = firstRow / 4; row < (firstRow + height) / 4; row++) {
                for (int column = 0; column < (half + 1) / 4; column++) {
                    Dxt3Block* left = (Dxt3Block*)SHAPE_getpixeladr(shape, centerColumn - (column + 1) * 4, row * 4, 0);
                    Dxt3Block* right = (Dxt3Block*)SHAPE_getpixeladr(shape, centerColumn + column * 4, row * 4, 0);
                    Dxt3Block savedLeft = *left;
                    Dxt3Block savedRight = *right;
                    FlipDxt1Block(&savedLeft.mColors);
                    FlipDxt1Block(&savedRight.mColors);
                    SWAP_BITS(savedLeft.mRow0Alpha0, savedLeft.mRow0Alpha3);
                    SWAP_BITS(savedLeft.mRow0Alpha1, savedLeft.mRow0Alpha2);
                    SWAP_BITS(savedLeft.mRow1Alpha0, savedLeft.mRow1Alpha3);
                    SWAP_BITS(savedLeft.mRow1Alpha1, savedLeft.mRow1Alpha2);
                    SWAP_BITS(savedLeft.mRow2Alpha0, savedLeft.mRow2Alpha3);
                    SWAP_BITS(savedLeft.mRow2Alpha1, savedLeft.mRow2Alpha2);
                    SWAP_BITS(savedLeft.mRow3Alpha0, savedLeft.mRow3Alpha3);
                    SWAP_BITS(savedLeft.mRow3Alpha1, savedLeft.mRow3Alpha2);
                    SWAP_BITS(savedRight.mRow0Alpha0, savedRight.mRow0Alpha3);
                    SWAP_BITS(savedRight.mRow0Alpha1, savedRight.mRow0Alpha2);
                    SWAP_BITS(savedRight.mRow1Alpha0, savedRight.mRow1Alpha3);
                    SWAP_BITS(savedRight.mRow1Alpha1, savedRight.mRow1Alpha2);
                    SWAP_BITS(savedRight.mRow2Alpha0, savedRight.mRow2Alpha3);
                    SWAP_BITS(savedRight.mRow2Alpha1, savedRight.mRow2Alpha2);
                    SWAP_BITS(savedRight.mRow3Alpha0, savedRight.mRow3Alpha3);
                    SWAP_BITS(savedRight.mRow3Alpha1, savedRight.mRow3Alpha2);
                    *left = savedRight;
                    *right = savedLeft;
                }
            }
        } else {
            for (int y = firstRow; y < firstRow + height; y++) {
                for (int x = 0; x < half; x++) {
                    unsigned char* left = (unsigned char*)SHAPE_getpixeladr(shape, centerColumn - x, y, 0);
                    unsigned char* right = (unsigned char*)SHAPE_getpixeladr(shape, centerColumn + x, y, 0);
                    unsigned char saved = *left;
                    *left = *right;
                    *right = saved;
                }
            }
        }
        break;
    }
    case 16: {
        for (int y = firstRow; y < firstRow + height; y++) {
            for (int x = 0; x < half; x++) {
                unsigned short* left = (unsigned short*)SHAPE_getpixeladr(shape, centerColumn - x, y, 0);
                unsigned short* right = (unsigned short*)SHAPE_getpixeladr(shape, centerColumn + x, y, 0);
                unsigned short saved = *left;
                *left = *right;
                *right = saved;
            }
        }
        break;
    }
    case 32: {
        for (int y = firstRow; y < firstRow + height; y++) {
            for (int x = 0; x < half; x++) {
                unsigned int* left = (unsigned int*)SHAPE_getpixeladr(shape, centerColumn - x, y, 0);
                unsigned int* right = (unsigned int*)SHAPE_getpixeladr(shape, centerColumn + x, y, 0);
                unsigned int saved = *left;
                *left = *right;
                *right = saved;
            }
        }
        break;
    }
    }
}

// Only the derived textures are owned here. The archive owns the base textures.
void cAssetTextureSet::ReleaseDerivedTextures()
{
    if (mTextures[kPictureMirroredHat]) {
        ::operator delete(mTextures[kPictureMirroredHat]);
        mTextures[kPictureMirroredHat] = 0;
    }
    if (mTextures[kPictureMirroredHelmet]) {
        ::operator delete(mTextures[kPictureMirroredHelmet]);
        mTextures[kPictureMirroredHelmet] = 0;
    }
    if (mTextures[kPictureMirroredJersey]) {
        ::operator delete(mTextures[kPictureMirroredJersey]);
        mTextures[kPictureMirroredJersey] = 0;
    }
    if (mTextures[kPictureMirroredJerseyFat]) {
        ::operator delete(mTextures[kPictureMirroredJerseyFat]);
        mTextures[kPictureMirroredJerseyFat] = 0;
    }
    if (mTextures[kPictureMirroredJerseyThin]) {
        ::operator delete(mTextures[kPictureMirroredJerseyThin]);
        mTextures[kPictureMirroredJerseyThin] = 0;
    }
    if (mTextures[kPictureMirroredJerseyBack]) {
        ::operator delete(mTextures[kPictureMirroredJerseyBack]);
        mTextures[kPictureMirroredJerseyBack] = 0;
    }
}

// Produces a mirrored copy without modifying the backing shape.
SHAPE* cAssetTextureSet::CloneMirroredShape(SHAPE*, SHAPE* source)
{
    SHAPE* copy = SHAPE_clone(source);
    int width = copy->width;
    int height = copy->height;
    int depth = SHAPE_depth(copy);
    FlipShape(copy, width, height, depth, width / 2, 0);
    return copy;
}

// Makes the mirrored pictures that a left-handed player wears. Only the front of the hat, with the club's
// sign, is flipped, and only the left half of the helmet.
void cAssetTextureSet::MirrorTextures()
{
    mTextures[kPictureMirroredHat] = SHAPE_clone(mTextures[kPictureHat]);
    int width = mTextures[kPictureMirroredHat]->width;
    int height = mTextures[kPictureMirroredHat]->height;
    int depth = SHAPE_depth(mTextures[kPictureMirroredHat]);
    int center = (int)(width * 0.765625f);
    center -= 2;
    int part = (int)(width * 0.46875f);
    part -= 4;
    FlipShape(mTextures[kPictureMirroredHat], part, height * 3 / 4, depth, center, height / 4);
    mTextures[kPictureMirroredHelmet] = SHAPE_clone(mTextures[kPictureHelmet]);
    width = mTextures[kPictureMirroredHelmet]->width;
    height = mTextures[kPictureMirroredHelmet]->height;
    depth = SHAPE_depth(mTextures[kPictureMirroredHelmet]);
    FlipShape(mTextures[kPictureMirroredHelmet], width / 2, height, depth, width / 4, 0);
    mTextures[kPictureMirroredJersey] = CloneMirroredShape(mTextures[kPictureMirroredJersey],
                                                           mTextures[kPictureJersey]);
    mTextures[kPictureMirroredJerseyFat] = CloneMirroredShape(mTextures[kPictureMirroredJerseyFat],
                                                              mTextures[kPictureJerseyFat]);
    mTextures[kPictureMirroredJerseyThin] = CloneMirroredShape(mTextures[kPictureMirroredJerseyThin],
                                                               mTextures[kPictureJerseyThin]);
    mTextures[kPictureMirroredJerseyBack] = CloneMirroredShape(mTextures[kPictureMirroredJerseyBack],
                                                               mTextures[kPictureJerseyBack]);
}

// Resolve the active keys, with a default class and color when no profile exists.
void cAssetTextureSet::UpdateProfile()
{
    const TextureSetProfile* profile = FindTextureSetProfile(mSourceKey, mVariantKey);
    if (profile != 0) {
        mProfile = *profile;
    } else {
        mProfile.Set(mSourceKey, mVariantKey, 0, 2);
    }
}

// A known profile uses this path when its class has mask 0x08 clear.
bool ProfileLacksClassFlag08(int sourceKey, int variantKey)
{
    const TextureSetProfile* profile = FindTextureSetProfile(sourceKey, variantKey);
    bool lacks;
    if (!profile)
        lacks = false;
    else if (gTextureSetClasses[profile->mClassIndex].mFlags & 0x08)
        lacks = false;
    else
        lacks = true;
    return lacks;
}

// Find the first profile for this pair of byte-sized keys.
const TextureSetProfile* FindTextureSetProfile(int sourceKey, int variantKey)
{
    unsigned char source = sourceKey;
    unsigned char variant = variantKey;
    for (int index = 0; index < kTextureSetProfileCount; ++index) {
        if (gTextureSetProfiles[index].mSourceKey == source &&
            gTextureSetProfiles[index].mVariantKey == variant)
            return &gTextureSetProfiles[index];
    }
    return 0;
}

// Return the indexed profile if it is within the table's upper bound.
const TextureSetProfile* GetTextureSetProfile(int index)
{
    if (index <= 430)
        return &gTextureSetProfiles[index];
    return 0;
}

// Test mask 0x20 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag20()
{
    if (gTextureSetClasses[mProfile.mClassIndex].mFlags & 0x20)
        return 1;
    return 0;
}

// Test mask 0x40 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag40()
{
    if (gTextureSetClasses[mProfile.mClassIndex].mFlags & 0x40)
        return 1;
    return 0;
}

// Test mask 0x10 in the texture layer flags for this set's class.
int cAssetTextureSet::HasClassFlag10()
{
    if (gTextureSetClasses[mProfile.mClassIndex].mFlags & 0x10)
        return 1;
    return 0;
}

// This layer uses the clear state of class mask 0x04.
bool cAssetTextureSet::LacksClassFlag04()
{
    if (gTextureSetClasses[mProfile.mClassIndex].mFlags & 0x04)
        return false;
    return true;
}

// This layer uses the clear state of class mask 0x08.
bool cAssetTextureSet::LacksClassFlag08()
{
    if (gTextureSetClasses[mProfile.mClassIndex].mFlags & 0x08)
        return false;
    return true;
}

extern int mb_default;

// The names of a model's texture layers: seven dirt marks, four rips and a label.
const char* gLayerSlotNames[kTextureLayerCount] = {
    "", "dbtl", "dbtr", "dcht", "dlll", "dllr", "dlul", "dlur", "drfl", "drfr", "drpl", "drpr", "mlbl",
};
// The texture for each of those.
const char* gLayerTextureNames[kTextureLayerCount] = {
    "", "dbtl", "dbtl", "dcht", "dcht", "dcht", "dbtl", "dbtl", "dbtl", "dbtl", "dbtl", "dbtl", "mlbl",
};

// The depth that stands for pictures of the kind GSH_5A3.
enum { kDepthRgb5a3 = 3555 };

SHAPE* CreateClearedShape(int width, int height, int depth);
void ClearShapePixels(SHAPE* shape, int depth);
void FillShapeRectangle(unsigned int red, unsigned int green, unsigned int blue, SHAPE* shape, int left,
                        int top, int width, int height);

// Starts without records and head pictures. The empty picture stands for whatever is missing.
cAssetTextureCache::cAssetTextureCache()
{
    mOverride = 0;
    mFallbackShape = 0; // set again below
    mRecords = 0;
    mRecordCount = 0;
    mHeadTextures = 0;
    mRamirezHairTextures = 0;
    mDamonHairTextures = 0;
    mGoggleFrameTextures = 0;
    mGoggleLensTextures = 0;
    mMajesticTextures = 0;
    mMouthTexture = 0;
    mTeethTexture = 0;
    mRamirezHair = 0;
    mDamonHair = 0;
    mGoggleFrame = 0;
    mGoggleLens = 0;
    mMajesticMark = 0;
    mFallbackShape = CreateClearedShape(8, 8, 0);
}

// Releases the records and the files of the heads. The pictures lie inside the files.
cAssetTextureCache::~cAssetTextureCache()
{
    ReleaseCacheRecords();
    if (mHeadTextures) {
        ReleaseResourceArchiveBuffer(mHeadTextures, 1);
        mHeadTextures = 0;
    }
    mMouthTexture = 0;
    mTeethTexture = 0;
    if (mRamirezHairTextures) {
        ReleaseResourceArchiveBuffer(mRamirezHairTextures, 1);
        mRamirezHairTextures = 0;
    }
    mRamirezHair = 0;
    if (mDamonHairTextures) {
        ReleaseResourceArchiveBuffer(mDamonHairTextures, 1);
        mDamonHairTextures = 0;
    }
    mDamonHair = 0;
    if (mGoggleFrameTextures) {
        ReleaseResourceArchiveBuffer(mGoggleFrameTextures, 1);
        mGoggleFrameTextures = 0;
    }
    mGoggleFrame = 0;
    if (mGoggleLensTextures) {
        ReleaseResourceArchiveBuffer(mGoggleLensTextures, 1);
        mGoggleLensTextures = 0;
    }
    mGoggleLens = 0;
    if (mMajesticTextures) {
        ReleaseResourceArchiveBuffer(mMajesticTextures, 1);
        mMajesticTextures = 0;
    }
    mMajesticTextures = 0; // again, where mMajesticMark should be cleared
}

// Makes the pictures that are drawn for each player and room for a face. The first records are for the
// umpires and the two teams' bullpen catchers, who share the same pictures apart from the colors.
void cAssetTextureCache::AllocateCacheRecords(int count)
{
    if (mRecords)
        ReleaseCacheRecords();
    mRecords = (AssetTextureCacheRecord*)new (0) char[(count + kSharedRecordCount) * sizeof(AssetTextureCacheRecord)];
    mRecordCount = count;
    int memoryClass = GetResourceMemoryPools()->GetMappedMemoryClass(0);
    for (int i = 0; i < mRecordCount + kSharedRecordCount; i++) {
        AssetTextureCacheRecord* record = &mRecords[i];
        record->mColors = CreateClearedShape(16, 16, 16);
        if (i == 0 || i >= kSharedRecordCount) {
            record->mName = CreateClearedShape(kNamePictureWidth, kNameHeight, 0);
            record->mNumbers[0] = CreateClearedShape(kNumberSize, kNumberSize, 0);
            record->mNumbers[1] = CreateClearedShape(kSmallNumberSize, kSmallNumberSize, 0);
            record->mVariant.mBuffer = MEM_allocz("Player Head Texture", kFaceFileSize, memoryClass | 0x400);
            if (!record->mVariant.mBuffer)
                record->mVariant.mBuffer = MEM_alloc("Player Head Texture", kFaceFileSize, mb_default | 0x400);
            record->mVariant.mShape = (SHAPE*)record->mVariant.mBuffer;
        } else {
            record->mName = mRecords[0].mName;
            record->mNumbers[0] = mRecords[0].mNumbers[0];
            record->mNumbers[1] = mRecords[0].mNumbers[1];
            record->mVariant.mBuffer = mRecords[0].mVariant.mBuffer;
            record->mVariant.mShape = mRecords[0].mVariant.mShape;
        }
        record->mLoaded = 0;
        record->Clear();
    }
}

// Releases the record store and the surfaces it owns. The two dependent entries
// share the first entry's backing buffer and three of its surfaces.
void cAssetTextureCache::ReleaseCacheRecords()
{
    int index = 0;
    if (mRecords) {
        for (; index < mRecordCount + kSharedRecordCount; ++index) {
            AssetTextureCacheRecord* record = &mRecords[index];
            if (index == 0) {
                mRecords[1].mVariant.mBuffer = 0;
                mRecords[2].mVariant.mBuffer = 0;
            }
            record->mLoaded = 0;
            if (record->mColors) {
                SHAPE_destroy(record->mColors);
            }
            if (index == 0 || index >= kSharedRecordCount) {
                if (record->mName) {
                    SHAPE_destroy(record->mName);
                }
                if (record->mNumbers[0]) {
                    SHAPE_destroy(record->mNumbers[0]);
                }
                if (record->mNumbers[1]) {
                    SHAPE_destroy(record->mNumbers[1]);
                }
                if (record->mVariant.mBuffer) {
                    MEM_free(record->mVariant.mBuffer);
                    record->mVariant.mBuffer = 0;
                }
            }
            record->mVariant.mShape = 0;
            ClearRecordKey(record);
        }
        if (mRecords) {
            delete[] mRecords;
            mRecords = 0;
        }
    }
    mFirstSet.Reset();
    mSecondSet.Reset();
    mUmpireSet.Reset();
    if (mOverride) {
        mOverride->Reset();
        if (mOverride) {
            delete mOverride;
            mOverride = 0;
        }
    }
    mRecordCount = 0;
}

// Invalidates lookups for the three fixed slots and the additional cache records.
void cAssetTextureCache::ClearRecordKeys()
{
    if (mRecords) {
        for (int index = 0; index < mRecordCount + kSharedRecordCount; ++index) {
            ClearRecordKey(&mRecords[index]);
        }
    }
}

// Clears the association and lookup key while retaining the entry's storage.
void cAssetTextureCache::ClearRecordKey(AssetTextureCacheRecord* record)
{
    record->Clear();
}

// Bind the supplied texture source to the first fixed set.
void cAssetTextureCache::BindFirstSet(const TextureSetSource* source)
{
    mFirstSet.Bind(source);
}

// Bind the supplied texture source to the second fixed set.
void cAssetTextureCache::BindSecondSet(const TextureSetSource* source)
{
    mSecondSet.Bind(source);
}

// Allocates the override set on demand and replaces its previous archive.
void cAssetTextureCache::BindOverrideSet(const TextureSetSource* source)
{
    if (!mOverride) {
        mOverride = new ((cMemHeap*)0x100) cAssetTextureSet;
    }
    int hasArchive = mOverride->mArchive ? 1 : 0;
    if (hasArchive) {
        mOverride->Reset();
    }
    mOverride->Bind(source);
}

// Load the umpires' pictures, for a game of today or of the old times.
void cAssetTextureCache::BindFallbackSet(int isCooperstown)
{
    mUmpireSet.LoadFallback(isCooperstown);
}

// The year of the uniform that someone wears.
int cAssetTextureCache::GetUniformYear(int textureSet, int slot, int useOverride)
{
    int year = 2004;
    if (slot == kSlotUmpire) {
        year = mUmpireSet.GetYear();
    } else if (useOverride) {
        if (mOverride)
            year = mOverride->GetYear();
    } else if (!textureSet) {
        year = mFirstSet.GetYear();
    } else {
        year = mSecondSet.GetYear();
    }
    return year;
}

// Whether a team's uniform is of a major league club. An override that isn't there gives 0.
int cAssetTextureCache::IsMajorLeagueUniform(int slot, int useOverride)
{
    int result = 0;
    if (useOverride) {
        if (mOverride)
            result = mOverride->mIsMajorLeague;
    } else if (!slot) {
        result = mFirstSet.mIsMajorLeague;
    } else {
        result = mSecondSet.mIsMajorLeague;
    }
    return result;
}

// Whether a team's uniform is of a minor league club. An override that isn't there gives 0.
int cAssetTextureCache::IsMinorLeagueUniform(int slot, int useOverride)
{
    int result = 0;
    if (useOverride) {
        if (mOverride)
            result = mOverride->mIsMinorLeague;
    } else if (!slot) {
        result = mFirstSet.mIsMinorLeague;
    } else {
        result = mSecondSet.mIsMinorLeague;
    }
    return result;
}

// Loads the pictures that all uniforms share: skin, gloves, the body's parts and the heads.
void cAssetTextureCache::LoadPlayerTextures()
{
    char path[32];
    sprintf(path, "models/textures/flesh.%s", "gsh");
    mSkinTextures = LoadResource(path, 0x400, 1, 0);
    sprintf(path, "models/textures/cglv.%s", "gsh");
    mCatcherGloveTextures = LoadResource(path, 0x400, 1, 0);
    sprintf(path, "models/textures/fglv.%s", "gsh");
    mFielderGloveTextures = LoadResource(path, 0x400, 1, 0);
    sprintf(path, "models/textures/basebody.%s", "gsh");
    mTextureArchive = LoadResource(path, 0x400, 1, 0);
    LoadHeadTextures();
}

// Apply the named cached textures to the model's twelve auxiliary slots.
void cAssetTextureCache::BindCachedModelLayers(EAGL::Model* model, const AssetTextureKey* key)
{
    for (int layer = 1; layer < kTextureLayerCount; ++layer) {
        SHAPE* shape = FindCachedTexture(&key->mLayerOverride[layer].mOn, gLayerTextureNames[layer]);
        if (!shape) {
            shape = mFallbackShape;
        }
        model->SetTexture(gLayerSlotNames[layer], shape);
    }
}

// Use the fallback shape for an overridden or unavailable texture layer.
SHAPE* cAssetTextureCache::FindCachedTexture(const unsigned int* layerOverride, const char* textureName)
{
    SHAPE* shape = 0;
    if (!*layerOverride)
        shape = SHAPE_find(mTextureArchive, textureName);
    if (!shape)
        shape = mFallbackShape;
    return shape;
}

// Routes a valid binding mode to its texture adapter.
void cAssetTextureCache::BindModelTextures(EAGL::Model* model, AssetTextureCacheRecord* bindings,
                                           int mode, const AssetTextureKey* key)
{
    switch (mode) {
    case 0:
    case 1:
    case 2:
        SetPlayerTextures(model, bindings, key);
        break;
    case 3:
        SetFarPlayerTextures(model, bindings, key);
        break;
    }
}

// Bind a named model slot to the requested texture in the supplied archive.
void cAssetTextureCache::SetModelTextureFromArchive(EAGL::Model* model, void* archive,
                                                    const char* textureName, const char* archiveName)
{
    SHAPE* shape = SHAPE_find(archive, archiveName);
    model->SetTexture(textureName, shape);
}

// Fill a named model slot from the indexed texture in the selected set.
void cAssetTextureCache::SetModelTextureFromSet(EAGL::Model* model, cAssetTextureSet* set,
                                               const char* textureName, int index)
{
    SHAPE* shape = set->GetTexture(index);
    model->SetTexture(textureName, shape);
}

extern bool gOverrideRightFielderUniform;
extern bool gOverrideHead;

// Puts the hat, the jersey and its sleeves on the model.
void cAssetTextureCache::SetJerseyTextures(EAGL::Model* model, cAssetTextureSet* set,
                                           const AssetTextureKey* key)
{
    SHAPE* front = 0;
    SHAPE* back = 0;
    SHAPE* leftSleeve;
    SHAPE* rightSleeve;
    if (key->mBankCode == kSlotBench && !key->mNoJacket) {
        back = set->GetTexture(cAssetTextureSet::kPictureJacketBack);
        leftSleeve = rightSleeve = set->GetTexture(cAssetTextureSet::kPictureJacketSleeves);
    } else {
        leftSleeve = set->GetTexture(cAssetTextureSet::kPictureSleeveLeft);
        rightSleeve = set->GetTexture(cAssetTextureSet::kPictureSleeveRight);
    }
    if (key->mLeftHanded) {
        SHAPE* sleeve = leftSleeve;
        leftSleeve = rightSleeve;
        rightSleeve = sleeve;
        SetModelTextureFromSet(model, set, "hats", cAssetTextureSet::kPictureMirroredHat);
        SetModelTextureFromSet(model, set, "hlm1", cAssetTextureSet::kPictureMirroredHelmet);
        if (key->mBankCode != kSlotBench || key->mNoJacket)
            back = set->GetTexture(cAssetTextureSet::kPictureMirroredJerseyBack);
    } else {
        SetModelTextureFromSet(model, set, "hats", cAssetTextureSet::kPictureHat);
        SetModelTextureFromSet(model, set, "hlm1", cAssetTextureSet::kPictureHelmet);
        if (key->mBankCode != kSlotBench || key->mNoJacket)
            back = set->GetTexture(cAssetTextureSet::kPictureJerseyBack);
    }
    if (key->mBankCode == kSlotUmpire) {
        front = set->GetTexture(cAssetTextureSet::kPictureJersey);
    } else if (key->mBankCode == kSlotBench && !key->mNoJacket) {
        front = set->GetTexture(cAssetTextureSet::kPictureJacketFront);
    } else if (key->mLeftHanded) {
        switch (key->mBodyType) {
        case 0:
            front = set->GetTexture(cAssetTextureSet::kPictureMirroredJerseyThin);
            break;
        case 1:
            front = set->GetTexture(cAssetTextureSet::kPictureMirroredJersey);
            break;
        case 2:
            front = set->GetTexture(cAssetTextureSet::kPictureMirroredJerseyFat);
            break;
        }
    } else {
        switch (key->mBodyType) {
        case 0:
            front = set->GetTexture(cAssetTextureSet::kPictureJerseyThin);
            break;
        case 1:
            front = set->GetTexture(cAssetTextureSet::kPictureJersey);
            break;
        case 2:
            front = set->GetTexture(cAssetTextureSet::kPictureJerseyFat);
            break;
        }
    }
    model->SetTexture("jerk", back);
    model->SetTexture("merk", back);
    model->SetTexture("jers", front);
    model->SetTexture("jerf", front);
    model->SetTexture("jert", front);
    model->SetTexture("merf", front);
    model->SetTexture("mslv", leftSleeve);
    model->SetTexture("slvl", leftSleeve);
    model->SetTexture("slvr", rightSleeve);
}

// Puts the trousers on the model, with the socks the way the player wears them. Up to 1985 everyone wears
// them alike.
void cAssetTextureCache::SetLegTextures(EAGL::Model* model, cAssetTextureSet* set,
                                        const AssetTextureKey* key, int year)
{
    SHAPE* legs = 0;
    switch (key->mBankCode) {
    case kSlotUmpire:
        legs = set->GetTexture(cAssetTextureSet::kPictureLegsA);
        break;
    case kSlotCatcher:
    case kSlotBullpenCatcher:
        legs = set->GetTexture(cAssetTextureSet::kPictureLegsC);
        break;
    default:
        if (year <= 1985) {
            legs = set->GetTexture(cAssetTextureSet::kPictureLegsA);
        } else if (key->mSocks == SOCKS_LONG_TROUSERS) {
            legs = set->GetTexture(cAssetTextureSet::kPictureLegsD);
        } else if (key->mSocks == SOCKS_HIGH) {
            legs = set->GetTexture(cAssetTextureSet::kPictureLegsB);
        } else if (key->mSocks == SOCKS_NORMAL) {
            int build = key->mBoneProfile;
            if (build <= LAST_CREATED_BONE_PROFILE) {
                if (key->mBodyType == 0)
                    build = 26;
                else if (key->mBodyType == 1)
                    build = 31;
                else if (key->mBodyType == 2)
                    build = 36;
            }
            switch (build) {
            case 26:
            case 28:
            case 32:
                legs = set->GetTexture(cAssetTextureSet::kPictureLegsD);
                break;
            default:
                legs = set->GetTexture(cAssetTextureSet::kPictureLegsA);
                break;
            }
        }
        break;
    }
    model->SetTexture("lega", legs);
    model->SetTexture("legd", legs);
    model->SetTexture("uleg", legs);
}

// Puts the player's name and numbers on the model.
void cAssetTextureCache::SetNameTextures(EAGL::Model* model, AssetTextureCacheRecord* record,
                                         cAssetTextureSet* set, const AssetTextureKey* key)
{
    SHAPE* number = 0;
    SHAPE* smallNumber = 0;
    SHAPE* name = 0;
    if (record) {
        number = record->mNumbers[0];
        smallNumber = set->UsesAlternateSourceBuffer() ? record->mNumbers[1] : number;
        name = record->mName;
    }
    if (!name)
        name = mFallbackShape;
    if (key->mBankCode == kSlotUmpire || key->mBankCode == kSlotBullpenCatcher
        || key->mBankCode == kSlotBench)
        name = number = smallNumber = mFallbackShape;
    SHAPE* shownName = name;
    if (!set->LacksClassFlag08())
        shownName = mFallbackShape;
    model->SetTexture("name", key->mHideName ? mFallbackShape : shownName);
    if (key->mHideNumber) {
        model->SetTexture("nb33", mFallbackShape);
        model->SetTexture("nbfl", mFallbackShape);
        model->SetTexture("nmfl", mFallbackShape);
        model->SetTexture("nbfr", mFallbackShape);
        model->SetTexture("nmfr", mFallbackShape);
        model->SetTexture("nbsl", mFallbackShape);
        model->SetTexture("nmsl", mFallbackShape);
    } else {
        model->SetTexture("nb33", number);
        if (set->HasClassFlag40()) {
            if (key->mLeftHanded) {
                model->SetTexture("nbfl", mFallbackShape);
                model->SetTexture("nmfl", smallNumber);
            } else {
                model->SetTexture("nbfl", smallNumber);
                model->SetTexture("nmfl", mFallbackShape);
            }
        } else {
            model->SetTexture("nbfl", mFallbackShape);
            model->SetTexture("nmfl", mFallbackShape);
        }
        if (set->HasClassFlag20()) {
            if (key->mLeftHanded) {
                model->SetTexture("nbfr", mFallbackShape);
                model->SetTexture("nmfr", smallNumber);
            } else {
                model->SetTexture("nbfr", smallNumber);
                model->SetTexture("nmfr", mFallbackShape);
            }
        } else {
            model->SetTexture("nbfr", mFallbackShape);
            model->SetTexture("nmfr", mFallbackShape);
        }
        if (set->HasClassFlag10()) {
            if (key->mLeftHanded) {
                model->SetTexture("nbsl", mFallbackShape);
                model->SetTexture("nmsl", smallNumber);
            } else {
                model->SetTexture("nbsl", smallNumber);
                model->SetTexture("nmsl", mFallbackShape);
            }
        } else {
            model->SetTexture("nbsl", mFallbackShape);
            model->SetTexture("nmsl", mFallbackShape);
        }
    }
}

// Puts everything a player wears on a model that is seen from near.
void cAssetTextureCache::SetPlayerTextures(EAGL::Model* model, AssetTextureCacheRecord* record,
                                           const AssetTextureKey* key)
{
    cAssetTextureSet* set = SelectSet(key, 0);
    int year = set->GetYear();
    void* skin = mSkinTextures;
    void* body = mTextureArchive;
    char tone = key->mSkinTone <= 9 ? key->mSkinTone + '0' : key->mSkinTone - 10 + 'a';
    char name[16];
    SetModelTextureFromArchive(model, body, "sole", "sole");
    SetModelTextureFromArchive(model, body, "hshd", "hshd");
    SetModelTextureFromSet(model, set, "lace", cAssetTextureSet::kPictureLaces);
    SetModelTextureFromSet(model, set, "msk1", cAssetTextureSet::kPictureMask1);
    SetModelTextureFromSet(model, set, "msk2", cAssetTextureSet::kPictureMask2);
    SetModelTextureFromSet(model, set, "msk3", cAssetTextureSet::kPictureMask3);
    SetModelTextureFromSet(model, set, "hhlm", cAssetTextureSet::kPictureCatcherHelmet);
    SetModelTextureFromSet(model, set, "shn1", cAssetTextureSet::kPictureShinGuards);
    SetModelTextureFromSet(model, set, "shoe", cAssetTextureSet::kPictureShoes);
    SetModelTextureFromArchive(model, body, "shnb", key->mShinGuard == 2 ? "shnw" : "shnb");
    SetModelTextureFromArchive(model, body, "lbgh", key->mElbowGuard == 0 ? "lbgw" : "lbgh");
    SetModelTextureFromArchive(model, body, "lbgs", "lbgs");
    SetModelTextureFromSet(model, set, "wrbn", cAssetTextureSet::kPictureWristbands);
    SetModelTextureFromSet(model, set, "chst", cAssetTextureSet::kPictureChestProtector);
    sprintf(name, "%dcgl", year <= kLastOldGloveYear ? 4 : key->mGloveKind);
    SetModelTextureFromArchive(model, mCatcherGloveTextures, "cglv", name);
    sprintf(name, "%dfgl", year <= kLastOldGloveYear ? 6 : key->mFieldGloveColour);
    SetModelTextureFromArchive(model, mFielderGloveTextures, "fglv", name);
    if (key->mBankCode == kSlotBench && !key->mNoJacket) {
        SetModelTextureFromSet(model, set, "arms", cAssetTextureSet::kPictureJacketSleeves);
    } else if (key->mLongSleeves || gForceLongSleeves) {
        SetModelTextureFromSet(model, set, "arms", cAssetTextureSet::kPictureLongSleeves);
    } else {
        sprintf(name, "%carm", tone);
        SetModelTextureFromArchive(model, skin, "arms", name);
    }
    if (!key->mBatGlove) {
        sprintf(name, "%chdb", tone);
        SetModelTextureFromArchive(model, skin, "hndb", name);
        sprintf(name, "%chdt", tone);
        SetModelTextureFromArchive(model, skin, "hndt", name);
    } else {
        SetModelTextureFromSet(model, set, "hndt", cAssetTextureSet::kPictureBatGloveTop);
        SetModelTextureFromSet(model, set, "hndb", cAssetTextureSet::kPictureBatGloveBottom);
    }
    SetJerseyTextures(model, set, key);
    SetLegTextures(model, set, key, year);
    SetNameTextures(model, record, set, key);
    model->SetTexture("mout", mMouthTexture);
    model->SetTexture("teet", mTeethTexture);
    model->SetTexture("hair", mRamirezHair);
    model->SetTexture("hail", mDamonHair);
    model->SetTexture("fram", mGoggleFrame);
    model->SetTexture("lens", mGoggleLens);
    model->SetTexture("majt", mMajesticMark);
    BindCachedModelLayers(model, key);
}

// The model that is seen from afar has one picture for the uniform, one for the colors and the
// number on the back.
void cAssetTextureCache::SetFarPlayerTextures(EAGL::Model* model, AssetTextureCacheRecord* record,
                                              const AssetTextureKey* key)
{
    SHAPE* number = 0;
    SHAPE* uniform = SelectSet(key, 0)->GetTexture(cAssetTextureSet::kPictureFarModel);
    SHAPE* colors = 0;
    if (record) {
        colors = record->mColors;
        number = record->mNumbers[0];
    }
    model->SetTexture("pplr", colors);
    model->SetTexture("llod", uniform);
    if (key->mBankCode == kSlotUmpire || key->mBankCode == kSlotBullpenCatcher
        || key->mBankCode == kSlotBench)
        number = mFallbackShape;
    model->SetTexture("nb33", number);
}

// Finds the record with a player's pictures, or takes the one that was used longest ago, and brings
// it up to date. The umpires share a record, and so do each team's bullpen catchers.
AssetTextureCacheRecord* cAssetTextureCache::GetPlayerTextures(cPlayer* player,
                                                               const AssetTextureKey* key)
{
    AssetTextureCacheRecord* found = 0;
    FaceTextureId id(key);
    bool hasFace = false;
    if (key->mBankCode == kSlotUmpire) {
        found = &mRecords[0];
    } else if (key->mBankCode == kSlotBullpenCatcher && key->mTextureSetSlot == 0) {
        found = &mRecords[1];
    } else if (key->mBankCode == kSlotBullpenCatcher && key->mTextureSetSlot == 1) {
        found = &mRecords[2];
    } else {
        AssetTextureCacheRecord* unused = 0;
        AssetTextureCacheRecord* oldest = 0;
        int oldestUse = gFrameCount - 1;
        for (int i = kSharedRecordCount; i < mRecordCount + kSharedRecordCount; i++) {
            AssetTextureCacheRecord* record = &mRecords[i];
            if (player == record->mOwner && !gOverrideHead && !gOverrideRightFielderUniform
                && (id == record->mId || id.IsSamePlayer(record->mId))) {
                found = record;
                hasFace = true;
                break;
            }
        }
        if (!found) {
            for (int i = kSharedRecordCount; i < mRecordCount + kSharedRecordCount; i++) {
                AssetTextureCacheRecord* record = &mRecords[i];
                if (player == record->mOwner && id == record->mId) {
                    found = record;
                    break;
                }
                if (!record->mOwner) {
                    unused = record;
                } else if (record->mLastUsed < oldestUse) {
                    oldestUse = record->mLastUsed;
                    oldest = record;
                }
            }
            if (!found) {
                if (unused) {
                    if (unused->mOwner) // never: unused is a record without an owner
                        unused->mOwner->ClearModelsWithTextures(unused);
                    found = unused;
                } else if (oldest) {
                    if (oldest->mOwner)
                        oldest->mOwner->ClearModelsWithTextures(oldest);
                    found = oldest;
                }
            }
        }
    }
    if (found) {
        if (found->mId != id) {
            if (!hasFace)
                LoadFace(found, key);
            DrawNumbers(found, key);
            DrawName(found, key);
            DrawColors(found, key);
            found->mId = id;
            // The shared pictures now belong to this key. The catcher, who has a record like the other
            // players, marks them too, so they are drawn again for the next one who shares them.
            if (key->mBankCode == kSlotUmpire || key->mBankCode == kSlotCatcher
                || key->mBankCode == kSlotBullpenCatcher) {
                mRecords[0].mId = id;
                mRecords[1].mId = id;
                mRecords[2].mId = id;
            }
        } else if (gOverrideRightFielderUniform && key->mTextureSetSlot == 0
                   && key->mBankCode == kSlotRightFielder && gTeamUniformChanged) {
            gTeamUniformChanged = 0;
            DrawNumbers(found, key);
            DrawName(found, key);
        }
        found->mOwner = player;
        found->mLastUsed = gFrameCount;
    }
    return found;
}

// Packs what a player's face depends on.
void FaceTextureId::Set(const AssetTextureKey* key)
{
    mWords[0] = 0;
    mWords[1] = 0;
    mWords[2] = 0;
    mFields.mBoneProfile = key->mBoneProfile & 0x3F;
    if (key->mLeftHanded)
        mFields.mLeftHanded = 1;
    mFields.mJerseyNumber = key->mJerseyNumber & 0x7F;
    mFields.mNameHash = key->mNameHash;
    mFields.mSkinTone = key->mSkinTone & 0xF;
    mFields.mTextureSetSlot = key->mTextureSetSlot & 1;
    mFields.mIsSet = 1;
    mFields.mSeries = key->mSeries & 0x3FF;
    mFields.mFirstVariant = key->mFirstVariant & 7;
    mFields.mThirdVariant = key->mThirdVariant & 7;
    mFields.mSecondVariant = key->mSecondVariant & 0xF;
}

// Loads the face for a record. The umpires and the bullpen catchers share theirs, so it is loaded
// once, unless the key has a name.
void cAssetTextureCache::LoadFace(AssetTextureCacheRecord* record, const AssetTextureKey* key)
{
    FaceTextureId id(key); // not used
    bool isShared = false;
    bool needsFace;
    if (key->mBankCode == kSlotUmpire || key->mBankCode == kSlotBullpenCatcher) {
        if (!record->mLoaded) {
            needsFace = true;
            isShared = true;
        } else
            needsFace = false;
    } else
        needsFace = true;
    if (needsFace) {
        if (record->mOwner)
            record->mOwner->ClearModelsWithTextures(record);
        if (key->mCategory)
            LoadOwnFace(&record->mVariant, key);
        else
            LoadVariantShape(&record->mVariant, key);
        record->mLoaded = 1;
        if (isShared && !key->mLastName[0]) {
            mRecords[0].mLoaded = 1;
            mRecords[0].mVariant.mShape = record->mVariant.mShape;
            mRecords[1].mLoaded = 1;
            mRecords[1].mVariant.mShape = record->mVariant.mShape;
            mRecords[2].mLoaded = 1;
            mRecords[2].mVariant.mShape = record->mVariant.mShape;
        }
    }
}

// Loads the face of a player who has a head of their own.
void cAssetTextureCache::LoadOwnFace(AssetTextureShapeRecord* stored, const AssetTextureKey* key)
{
    char name[64] = "";
    sprintf(name, "models.big|c%03d.%s", key->mSeries, "gsh");
    LoadPackedResourceIntoBuffer(name, stored->mBuffer, kFaceFileSize);
    stored->mShape = SHAPE_find(stored->mBuffer, "face");
}

static const AssetTextureColor gTextureSetColors[158] = {
    { 0, 0, 0 }, { 96, 24, 24 }, { 31, 34, 60 }, { 33, 54, 37 }, { 40, 40, 40 }, { 179, 176, 169 },
    { 57, 103, 78 }, { 193, 156, 72 }, { 33, 43, 55 }, { 46, 64, 116 }, { 28, 41, 86 }, { 34, 48, 95 },
    { 21, 36, 73 }, { 47, 47, 47 }, { 22, 22, 22 }, { 127, 35, 35 }, { 44, 51, 66 }, { 47, 85, 120 },
    { 26, 32, 43 }, { 173, 170, 159 }, { 27, 40, 84 }, { 26, 26, 26 }, { 27, 27, 27 }, { 43, 55, 78 },
    { 31, 43, 63 }, { 25, 33, 48 }, { 158, 156, 150 }, { 30, 41, 75 }, { 29, 29, 31 }, { 30, 30, 30 },
    { 123, 24, 24 }, { 25, 35, 52 }, { 19, 50, 108 }, { 21, 26, 35 }, { 17, 48, 40 }, { 10, 10, 10 },
    { 19, 19, 19 }, { 25, 26, 25 }, { 28, 36, 49 }, { 17, 34, 68 }, { 51, 24, 75 }, { 43, 26, 64 },
    { 16, 16, 16 }, { 36, 34, 34 }, { 39, 39, 39 }, { 21, 41, 76 }, { 31, 46, 81 }, { 48, 60, 102 },
    { 31, 38, 56 }, { 51, 32, 30 }, { 29, 29, 29 }, { 31, 31, 31 }, { 35, 58, 103 }, { 27, 50, 95 },
    { 24, 30, 66 }, { 123, 36, 36 }, { 3, 3, 3 }, { 27, 25, 25 }, { 154, 42, 42 }, { 39, 41, 64 },
    { 38, 34, 75 }, { 15, 30, 56 }, { 14, 19, 59 }, { 24, 24, 24 }, { 164, 133, 31 }, { 33, 33, 33 },
    { 107, 27, 27 }, { 161, 161, 161 }, { 145, 145, 145 }, { 46, 55, 73 }, { 24, 33, 60 },
    { 2, 41, 114 }, { 20, 20, 20 }, { 21, 21, 21 }, { 18, 18, 18 }, { 20, 42, 88 }, { 38, 56, 95 },
    { 19, 39, 88 }, { 34, 34, 34 }, { 116, 14, 14 }, { 91, 18, 18 }, { 9, 9, 9 }, { 23, 30, 39 },
    { 37, 37, 37 }, { 2, 27, 50 }, { 25, 25, 25 }, { 6, 7, 36 }, { 27, 47, 70 }, { 21, 18, 52 },
    { 15, 45, 38 }, { 27, 30, 29 }, { 106, 11, 23 }, { 19, 28, 49 }, { 31, 37, 55 }, { 17, 23, 57 },
    { 9, 29, 26 }, { 17, 43, 78 }, { 27, 50, 77 }, { 109, 20, 20 }, { 36, 36, 36 }, { 12, 12, 12 },
    { 41, 41, 41 }, { 27, 33, 46 }, { 124, 23, 34 }, { 103, 19, 19 }, { 30, 31, 71 }, { 143, 20, 20 },
    { 36, 28, 53 }, { 13, 29, 55 }, { 24, 42, 59 }, { 46, 46, 46 }, { 120, 25, 31 }, { 30, 14, 51 },
    { 116, 15, 28 }, { 6, 18, 30 }, { 21, 46, 93 }, { 26, 39, 69 }, { 25, 36, 59 }, { 22, 46, 73 },
    { 5, 30, 87 }, { 21, 40, 91 }, { 9, 31, 86 }, { 34, 39, 51 }, { 16, 18, 31 }, { 15, 37, 60 },
    { 18, 33, 75 }, { 32, 45, 64 }, { 43, 29, 11 }, { 9, 45, 97 }, { 247, 247, 247 }, { 38, 88, 155 },
    { 42, 42, 42 }, { 26, 34, 45 }, { 56, 104, 67 }, { 232, 115, 36 }, { 200, 49, 51 }, { 68, 30, 139 },
    { 56, 104, 167 }, { 40, 69, 27 }, { 13, 29, 54 }, { 240, 227, 79 }, { 199, 24, 37 }, { 44, 66, 45 },
    { 60, 60, 60 }, { 35, 43, 66 }, { 31, 45, 95 }, { 26, 34, 58 }, { 44, 44, 101 }, { 24, 46, 83 },
    { 15, 22, 47 }, { 16, 27, 66 }, { 55, 65, 85 }, { 116, 31, 31 }, { 23, 46, 91 }, { 132, 17, 17 },
    { 110, 38, 38 }, { 9, 54, 97 }, { 0, 0, 0 },
};

// Forms the archive name from the four texture selectors.
char* FormatTextureVariantFileName(char* name, int series, int firstVariant, int secondVariant,
                                   int thirdVariant)
{
    sprintf(name, "g%c%c%c%c.%s", 'a' + series, 'a' + firstVariant, 'a' + secondVariant,
            'a' + thirdVariant, "gsh");
    return name;
}

// Converts the series in the key into its archive selector.
char* FormatTextureVariantFileName(char* name, const AssetTextureKey* key)
{
    return FormatTextureVariantFileName(name, key->mSeries - GENERIC_FACE, key->mFirstVariant,
                                        key->mSecondVariant, key->mThirdVariant);
}

// Copies the variant into the existing archive buffer and binds its named shape.
void cAssetTextureCache::LoadVariantShape(AssetTextureShapeRecord* stored,
                                          const AssetTextureKey* key)
{
    char path[64];
    FormatTextureVariantFileName(path, key);
    void* source = LoadPackedResourceFile(path, 0x500);
    MEM_copy(stored->mBuffer, source, MEM_size(source));
    DCStoreRange(stored->mBuffer, kFaceFileSize);
    MEM_free(source);
    stored->mShape = SHAPE_find(stored->mBuffer, "face");
}

// The colors of the gloves by number, and of any glove of the years up to 1941.
AssetTextureColor sGloveColors[5] = {
    { 167, 115, 49 }, { 109, 72, 34 }, { 64, 65, 67 }, { 50, 73, 111 }, { 98, 51, 60 },
};
AssetTextureColor sOldGloveColor = { 156, 106, 80 };
// The colors of the skin by tone.
AssetTextureColor sSkinColors[11] = {
    { 183, 136, 119 }, { 171, 128, 114 }, { 165, 120, 98 }, { 178, 125, 101 }, { 166, 113, 93 },
    { 140, 93, 68 }, { 128, 75, 57 }, { 117, 71, 48 }, { 87, 57, 42 }, { 72, 48, 32 }, { 56, 40, 25 },
};
// Gives every player long sleeves when set. The debug menu sets it.
bool gForceLongSleeves = false;

void CopyIndexedPixels(SHAPE* target, SHAPE* source, int left, int top, int sourceLeft, int sourceTop,
                       int width, int height, int isMirrored, int targetWidth);
void BlendRgb5a3Pixels(SHAPE* target, SHAPE* source, int left, int top, int sourceLeft, int sourceTop,
                       int width, int height, const EAGL::Transform* transform, int isMirrored,
                       int targetWidth);
void BlendRgb565Pixels(SHAPE* target, SHAPE* source, int left, int top, int sourceLeft, int sourceTop,
                       int width, int height, const EAGL::Transform* transform, int isMirrored,
                       int targetWidth);
void BlendArgb8888Pixels(SHAPE* target, SHAPE* source, int left, int top, int sourceLeft, int sourceTop,
                         int width, int height, const EAGL::Transform* transform, int isMirrored,
                         int targetWidth);

// Writes a player's number into the two pictures, in the digits of the uniform.
void cAssetTextureCache::DrawNumbers(AssetTextureCacheRecord* record, const AssetTextureKey* key)
{
    char digits[3];
    char name[5];
    EAGL::Transform transform;
    void* fonts[2] = {0, 0};
    cAssetTextureSet* set = SelectSet(key, 1);
    fonts[0] = set->mPrimaryBuffer;
    if (set->UsesAlternateSourceBuffer())
        fonts[1] = set->mAlternateBuffer;
    if (!set->LacksClassFlag04()) {
        digits[0] = 0;
    } else if (key->mJerseyNumber > 9) {
        digits[0] = '0' + key->mJerseyNumber / 10;
        digits[1] = '0' + key->mJerseyNumber % 10;
        digits[2] = 0;
    } else {
        digits[0] = '0' + key->mJerseyNumber;
        digits[1] = 0;
    }
    int count = strlen(digits);
    int widths[2] = {kNumberSize, kSmallNumberSize};
    SHAPE* numbers[2] = {record->mNumbers[0], record->mNumbers[1]};
    for (int i = 0; i < 2; i++) {
        if (fonts[i]) {
            int border = 0; // 1 before its first use
            SHAPE* zero = SHAPE_find(fonts[i], "zig0");
            int width = zero->width;
            int height = zero->height;
            int left = (widths[i] - count * width) / 2;
            const SHAPE* fontPalette = SHAPE_clut(zero);
            const SHAPE* palette = SHAPE_clut(numbers[i]);
            const unsigned short* from = (const unsigned short*)INLINESHAPE_data(fontPalette);
            unsigned short* to = (unsigned short*)INLINESHAPE_data(palette);
            for (int color = 0; color < kPaletteSize; color++)
                to[color] = from[color];
            DCStoreRange(to, kPaletteSize * sizeof(unsigned short));
            ClearShapePixels(numbers[i], 8);
            for (int digit = 0; digit < count; digit++) {
                if (digit == 0)
                    border = 1;
                sprintf(name, "zig%c", digits[digit]);
                SHAPE* glyph = SHAPE_find(fonts[i], name);
                int depth = SHAPE_depth(glyph);
                if (SHAPE_type(depth) == GSH_5A3)
                    depth = kDepthRgb5a3;
                if (depth == 15)
                    depth = 16;
                transform.BuildIdentity();
                switch (depth) {
                case kDepthRgb5a3:
                    BlendRgb5a3Pixels(numbers[i], glyph, left + digit * width + border, 1, border, 1,
                                      width - 2 * border, height - 2, &transform,
                                      key->mLeftHanded, 0);
                    break;
                case 8:
                    CopyIndexedPixels(numbers[i], glyph, left + digit * width + border, 1, border, 1,
                                      width - 2 * border, height - 2, key->mLeftHanded, 0);
                    break;
                case 16:
                    BlendRgb565Pixels(numbers[i], glyph, left + digit * width + border, 1, border, 1,
                                      width - 2 * border, height - 2, &transform,
                                      key->mLeftHanded, 0);
                    break;
                case 32:
                    BlendArgb8888Pixels(numbers[i], glyph, left + digit * width + border, 1, border, 1,
                                        width - 2 * border, height - 2, &transform,
                                        key->mLeftHanded, 0);
                    break;
                }
            }
        }
    }
}

// Writes a player's name into the picture over the number, in the letters of the uniform. A font has
// either capitals or small letters. An odd and an even number of letters are told apart, but both are put
// in the middle in the same way.
void cAssetTextureCache::DrawName(AssetTextureCacheRecord* record, const AssetTextureKey* key)
{
    char name[16];
    strncpy(name, key->mLastName, 14);
    name[14] = 0;
    bool isSmall = false;
    int length = strlen(name);
    void* font = SelectSet(key, 1)->mPrimaryBuffer;
    SHAPE* first = SHAPE_find((SHAPEFILE*)font, "A___");
    if (!first) {
        isSmall = true;
        first = SHAPE_find(font, "a___");
    }
    const SHAPE* fontPalette = SHAPE_clut(first);
    const SHAPE* palette = SHAPE_clut(record->mName);
    const unsigned short* from = (const unsigned short*)INLINESHAPE_data(fontPalette);
    unsigned short* to = (unsigned short*)INLINESHAPE_data(palette);
    for (int color = 0; color < fontPalette->width; color++)
        to[color] = from[color];
    DCStoreRange(to, fontPalette->width * sizeof(unsigned short));
    ClearShapePixels(record->mName, 8);
    bool isOdd = length % 2 != 0;
    int left;
    if (isOdd)
        left = kNameWidth / 2 - length * (kLetterWidth / 2);
    else
        left = kNameWidth / 2 - length * (kLetterWidth / 2);
    EAGL::Transform transform;
    transform.BuildIdentity();
    for (int i = 0; i < length; i++) {
        if (isSmall) {
            if (name[i] >= 'A' && name[i] <= 'Z')
                name[i] += 'a' - 'A';
            if (name[i] < 'a' || name[i] > 'z')
                continue;
        } else {
            if (name[i] >= 'a' && name[i] <= 'z')
                name[i] -= 'a' - 'A';
            if (name[i] < 'A' || name[i] > 'Z')
                continue;
        }
        char glyphName[8];
        sprintf(glyphName, "%c___", name[i]);
        SHAPE* glyph = SHAPE_find(font, glyphName);
        if (!glyph)
            glyph = SHAPE_find(font, "zig0");
        int depth = SHAPE_depth(glyph);
        if (SHAPE_type(depth) == GSH_5A3)
            depth = kDepthRgb5a3;
        if (depth == 15)
            depth = 16;
        depth = 8; // whatever the letter's own is, so only the numbers of a palette are copied
        switch (depth) {
        case kDepthRgb5a3:
            BlendRgb5a3Pixels(record->mName, glyph, left, 0, 0, 0, kLetterWidth, kNameHeight, &transform,
                              key->mLeftHanded, kNameWidth);
            break;
        case 8:
            CopyIndexedPixels(record->mName, glyph, left, 0, 0, 0, kLetterWidth, kNameHeight, key->mLeftHanded,
                              kNameWidth);
            break;
        case 16:
            BlendRgb565Pixels(record->mName, glyph, left, 0, 0, 0, kLetterWidth, kNameHeight, &transform,
                              key->mLeftHanded, kNameWidth);
            break;
        case 32:
            BlendArgb8888Pixels(record->mName, glyph, left, 0, 0, 0, kLetterWidth, kNameHeight, &transform,
                                key->mLeftHanded, kNameWidth);
            break;
        }
        left += kLetterWidth;
    }
}

// Supplies the profile palette color when the two keys are recognized.
void cAssetTextureCache::GetProfileColor(const TextureSetSource* source, AssetTextureColor* output)
{
    const TextureSetProfile* profile = FindTextureSetProfile(source->mSourceKey, source->mVariantKey);
    if (profile)
        *output = gTextureSetColors[profile->mColorIndex];
}

// Selects the fixed, fallback, or override texture set for an existing key.
cAssetTextureSet* cAssetTextureCache::SelectSet(const AssetTextureKey* key, int skipFallback)
{
    if (skipFallback == 0 && key->mBankCode == kSlotUmpire) {
        return &mUmpireSet;
    }
    if (key->mForceOverride || (gOverrideRightFielderUniform && gTeamUniformForced && mOverride &&
                                key->mTextureSetSlot == 0 && key->mBankCode == kSlotRightFielder)) {
        return mOverride ? mOverride : &mFirstSet;
    }
    return key->mTextureSetSlot == 1 ? &mSecondSet : &mFirstSet;
}

// Fills the small picture of the model that is seen from afar: the sleeves, the skin and the glove.
void cAssetTextureCache::DrawColors(AssetTextureCacheRecord* record, const AssetTextureKey* key)
{
    ClearShapePixels(record->mColors, 16);
    cAssetTextureSet* set = SelectSet(key, 1);
    SHAPE* colors = record->mColors;
    AssetTextureColor sleeve;
    if (key->mLongSleeves) {
        TextureSetSource source = set->mSource;
        GetProfileColor(&source, &sleeve);
    } else
        sleeve = sSkinColors[key->mSkinTone];
    FillShapeRectangle(sleeve.mRed, sleeve.mGreen, sleeve.mBlue, colors, 0, 0, 8, 8);
    AssetTextureColor skin = sSkinColors[key->mSkinTone];
    FillShapeRectangle(skin.mRed, skin.mGreen, skin.mBlue, colors, 0, 8, 8, 8);
    AssetTextureColor glove;
    if (set->GetYear() <= kLastOldGloveYear) {
        glove = sOldGloveColor;
    } else if (key->mBankCode == kSlotCatcher) {
        switch (key->mFieldGloveColour - 1) {
        case 0:
            glove = sGloveColors[0];
            break;
        case 1:
        case 4:
            glove = sGloveColors[1];
            break;
        case 2:
        case 3:
        default:
            glove = sGloveColors[2];
            break;
        }
    } else
        glove = sGloveColors[key->mFieldGloveColour - 1];
    FillShapeRectangle(glove.mRed, glove.mGreen, glove.mBlue, colors, 8, 0, 8, 8);
}

// Keeps the archive buffer live for the shape that points into it.
void LoadArchiveShape(const char* path, const char* name, void** archive, SHAPE** shape)
{
    *archive = LoadResource(path, 0x400, 1, 0);
    *shape = SHAPE_find(*archive, name);
}

// Loads what all heads share: the mouth and teeth, the hair of two players and one's goggles.
void cAssetTextureCache::LoadHeadTextures()
{
    char path[64] = "";
    sprintf(path, "models/textures/basehead.%s", "gsh");
    mHeadTextures = LoadResource(path, 0x400, 1, 0);
    mMouthTexture = SHAPE_find(mHeadTextures, "mout");
    mTeethTexture = SHAPE_find(mHeadTextures, "teet");
    LoadArchiveShape("models/textures/mannyramirezhair.gsh", "hair", &mRamirezHairTextures, &mRamirezHair);
    LoadArchiveShape("models/textures/johndamonhair.gsh", "hail", &mDamonHairTextures, &mDamonHair);
    LoadArchiveShape("models/textures/gagnegogglesframe.gsh", "gglf", &mGoggleFrameTextures, &mGoggleFrame);
    LoadArchiveShape("models/textures/gagnegoggleslens.gsh", "ggll", &mGoggleLensTextures, &mGoggleLens);
    LoadArchiveShape("models/textures/majt.gsh", "majt", &mMajesticTextures, &mMajesticMark);
}

// Copies a letter or a digit into a picture. Both number their colors from the same palette. For a
// left-handed player, whose model is mirrored, it is written from right to left.
void CopyIndexedPixels(SHAPE* target, SHAPE* source, int left, int top, int sourceLeft, int sourceTop,
                       int width, int height, int isMirrored, int targetWidth)
{
    if (!targetWidth)
        targetWidth = target->width;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            unsigned char* pixel = (unsigned char*)SHAPE_getpixeladr(source, sourceLeft + x, sourceTop + y, 0);
            COORD2 place;
            if (isMirrored)
                place.x = targetWidth - 1 - ((float)left + x);
            else
                place.x = (float)left + x;
            place.y = (float)top + y;
            *(unsigned char*)SHAPE_getpixeladr(target, (int)place.x, (int)place.y, 0) = *pixel;
        }
    }
    DCStoreRange(target, SHAPE_size(target));
}

// Draws a letter or a digit over a picture of the kind with fifteen or twelve bits of color.
void BlendRgb5a3Pixels(SHAPE* target, SHAPE* source, int left, int top, int sourceLeft, int sourceTop,
                       int width, int height, const EAGL::Transform* transform, int isMirrored,
                       int targetWidth)
{
    int rowWidth;
    if (!targetWidth)
        rowWidth = target->width;
    else
        rowWidth = targetWidth;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            COORD3 place;
            if (isMirrored)
                place.x = rowWidth - 1 - ((float)left + x);
            else
                place.x = (float)left + x;
            place.y = (float)top + y;
            place.z = 0.0f;
            transform->TransformPoint(place, place);
            const unsigned short* pixel = (const unsigned short*)SHAPE_getpixeladr(source, sourceLeft + x,
                                                                                   sourceTop + y, 0);
            unsigned short* under = (unsigned short*)SHAPE_getpixeladr(target, (int)place.x, (int)place.y, 0);
            if (*pixel & 0x8000) {
                *(unsigned short*)SHAPE_getpixeladr(target, (int)place.x, (int)place.y, 0) = *pixel;
            } else {
                int isOpaque = *under >> 15;
                unsigned int alpha = GetRgb5a3Alpha(isOpaque, under);
                unsigned int red = GetRgb5a3Red(isOpaque, under);
                unsigned int green = GetRgb5a3Green(isOpaque, under);
                unsigned int blue = GetRgb5a3Blue(isOpaque, under);
                unsigned int overAlpha = GetRgb5a3Alpha(0, pixel);
                unsigned int overRed = GetRgb5a3Red(0, pixel);
                unsigned int overGreen = GetRgb5a3Green(0, pixel);
                unsigned int overBlue = GetRgb5a3Blue(0, pixel);
                float share = overAlpha / 255.0f;
                *under = PackRgb5a3Color((unsigned char)((1.0f - share) * red + share * overRed),
                                         (unsigned char)((1.0f - share) * green + share * overGreen),
                                         (unsigned char)((1.0f - share) * blue + share * overBlue),
                                         (unsigned char)((1.0f - share) * alpha + share * overAlpha));
            }
        }
    }
    DCStoreRange(target, SHAPE_size(target));
}

// Empty: a letter of this kind is not drawn.
void BlendRgb565Pixels(SHAPE*, SHAPE*, int, int, int, int, int, int, const EAGL::Transform*, int, int)
{
}

// Pack eight-bit color components into a sixteen-bit 5:6:5 value.
unsigned int PackRGB565(unsigned int red, unsigned int green, unsigned int blue)
{
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | ((blue & 0xF8) >> 3);
}

// Pack the three color components with the alpha channel fully opaque.
unsigned int PackOpaqueARGB(unsigned int red, unsigned int green, unsigned int blue)
{
    unsigned int color = 0xFF000000;
    color |= green << 8;
    return (red << 16) | color | blue;
}

// Clears mip zero, using the first transparent palette entry for indexed shapes.
void ClearShapePixels(SHAPE* shape, int depth)
{
    int width = shape->width;
    int height = shape->height;
    switch (depth) {
    case kDepthRgb5a3:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned short*)SHAPE_getpixeladr(shape, x, y, 0) = 0;
            }
        }
        break;
    case 8: {
        int y = 0;
        const SHAPE* palette = SHAPE_clut(shape);
        int transparent = -1;
        for (; y < palette->width; ++y) {
            const unsigned short* color = (const unsigned short*)INLINESHAPE_data(palette) + y;
            if ((*color & 0xF000) == 0) {
                transparent = y;
                break;
            }
        }
        unsigned char paletteIndex = transparent;
        for (y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned char*)SHAPE_getpixeladr(shape, x, y, 0) = paletteIndex;
            }
        }
        DCStoreRange(shape, SHAPE_size(shape));
        break;
    }
    case 15:
    case 16:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned short*)SHAPE_getpixeladr(shape, x, y, 0) = 0;
            }
        }
        break;
    case 32:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned int*)SHAPE_getpixeladr(shape, x, y, 0) = 0;
            }
        }
        break;
    }
}

// Draws a letter or a digit over a picture of the kind with eight bits for each color. Unlike the others it
// doesn't write the picture back from the cache.
void BlendArgb8888Pixels(SHAPE* target, SHAPE* source, int left, int top, int sourceLeft, int sourceTop,
                         int width, int height, const EAGL::Transform* transform, int isMirrored,
                         int targetWidth)
{
    if (!targetWidth)
        targetWidth = target->width;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const unsigned int* pixel = (const unsigned int*)SHAPE_getpixeladr(source, sourceLeft + x, sourceTop + y,
                                                                               0);
            if (*pixel & 0xFF000000) {
                COORD3 place;
                if (isMirrored)
                    place.x = targetWidth - 1 - ((float)left + x);
                else
                    place.x = (float)left + x;
                place.y = (float)top + y;
                place.z = 0.0f;
                transform->TransformPoint(place, place);
                unsigned int* under = (unsigned int*)SHAPE_getpixeladr(target, (int)place.x, (int)place.y, 0);
                unsigned int overAlpha = *pixel >> 24;
                unsigned int overRed = (unsigned char)(*pixel >> 16);
                unsigned int overGreen = (unsigned char)(*pixel >> 8);
                unsigned int overBlue = (unsigned char)*pixel;
                unsigned int alpha = *under >> 24;
                unsigned int red = (unsigned char)(*under >> 16);
                unsigned int green = (unsigned char)(*under >> 8);
                unsigned int blue = (unsigned char)*under;
                float share = overAlpha / 255.0f;
                unsigned int newRed = (unsigned char)((1.0f - share) * red + share * overRed);
                unsigned int newGreen = (unsigned char)((1.0f - share) * green + share * overGreen);
                unsigned int newBlue = (unsigned char)((1.0f - share) * blue + share * overBlue);
                unsigned int newAlpha = (unsigned char)((1.0f - share) * alpha + share * overAlpha);
                *under = newAlpha << 24 | newRed << 16 | newGreen << 8 | newBlue;
            }
        }
    }
}

// Fills the requested mip-zero rectangle with a packed color.
// The cache callers use their dedicated 16-by-16 RGB565 layer.
void FillShapeRectangle(unsigned int red, unsigned int green, unsigned int blue, SHAPE* shape,
                        int left, int top, int width, int height)
{
    int depth = SHAPE_depth(shape);
    if (SHAPE_type(depth) == GSH_5A3) {
        depth = kDepthRgb5a3;
    }
    unsigned int rgb565 = PackRGB565(red, green, blue);
    unsigned int argb = PackOpaqueARGB(red, green, blue);
    unsigned int rgb5a3 = PackRgb5a3Color(red, green, blue, 255);
    switch (depth) {
    case 15:
    case 16:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned short*)SHAPE_getpixeladr(shape, x + left, y + top, 0) = rgb565;
            }
        }
        break;
    case 32:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned int*)SHAPE_getpixeladr(shape, x + left, y + top, 0) = argb;
            }
        }
        break;
    case kDepthRgb5a3:
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                *(unsigned int*)SHAPE_getpixeladr(shape, x + left, y + top, 0) = rgb5a3;
            }
        }
        DCStoreRange(shape, SHAPE_size(shape));
        break;
    }
}

// Creates a tiled shape with cleared pixels, adding a palette for indexed shapes.
SHAPE* CreateClearedShape(int width, int height, int depth)
{
    int pixelDepth = 8;
    if (depth > 0) {
        pixelDepth = depth;
    }

    SHAPE* shape;
    if (pixelDepth == 8) {
        shape = SHAPE_create(width, height, 8, 15, 0, 0x500, 0, 0);
        SHAPE* palette = (SHAPE*)SHAPE_clut(shape);
        *(unsigned int*)INLINESHAPE_data(palette) = 0;
    } else {
        shape = SHAPE_create(width, height, pixelDepth, 0, 0, 0x500, 0, 0);
    }
    SHAPE* swizzled = SHAPE_swizzle(shape);
    SHAPE_destroy(shape);
    shape = swizzled;
    ClearShapePixels(shape, pixelDepth);
    return shape;
}

const char* sBodyNames[kModelLevelCount] = {
    "models/hibody", "models/bgbody", "models/mebody", "models/lobody",
};
const char* sHeadNames[kModelLevelCount] = { "", "models/bghead", "models/mehead", "models/lohead" };
const char* sHead2004Names[kModelLevelCount] = {
    "", "models/bghead04", "models/mehead04", "models/lohead04",
};
const char* sShadowNames[cPackedAssetCache::kShadowCount] = { "models/hishadow.o", "models/loshadow.o" };
extern const char* gModelPartNames[];
extern const char* gHairPartName;

// Makes the models of the four detail levels. They stay empty until LoadModels.
cPackedAssetCache::cPackedAssetCache() : mBuffers(0), mBufferCount(0)
{
    for (int level = 0; level < kModelLevelCount; level++) {
        mModels[level] = new ((cMemHeap*)0) cPlayerModel[sModelCounts[level]];
        for (int i = 0; i < sModelCounts[level]; i++) {
            mModels[level][i].mPriority = level;
            mModels[level][i].mIndex = i;
        }
        mStagingHandles[level].mLoader = 0; // its own constructor has done this
    }
}

// Frees the buffers for the packed heads.
cPackedAssetCache::~cPackedAssetCache()
{
    ReleaseBuffers();
}

// Finds how large the players' head files are at most, for the debug menu's "Check models.big constants".
// The debug output that would show them isn't in this build.
void MeasureHeadFiles()
{
    int maxPacked = 0;
    int maxSize = 0;
    int maxRelocationSize = 0;
    int maxFacePacked = 0;
    void* header = LoadResourceArchiveHeader("models.big", 0x100);
    int count = BIG_count(header);
    for (int i = 0; i < count; i++) {
        int size = 0;
        const char* name = BIG_locate(header, 0, i, 0, &size);
        int length = strlen(name);
        if ((name[0] == 'c' || name[0] == 'g') && strcmp(&name[length - 4], ".ord") == 0) {
            maxPacked = Max(FILE_sizepackz(name), maxPacked);
            maxSize = Max(size, maxSize);
        } else if ((name[0] == 'c' || name[0] == 'g') && strcmp(&name[length - 4], ".orl") == 0) {
            maxRelocationSize = Max(size, maxRelocationSize);
        } else if (name[0] == 'c' && strcmp(&name[length - 3], "gsh") == 0) {
            maxFacePacked = Max(FILE_sizepackz(name), maxFacePacked);
        }
    }
    MEM_free(header);
    float unused = 0.9f; // The results are not used either.
}

// Takes the textures off every model and forgets who used it, with everything that was loaded.
void cPackedAssetCache::ResetCachedResources()
{
    int i;
    for (i = 0; i < kModelLevelCount; i++) {
        for (int j = 0; j < sModelCounts[i]; j++) {
            cPlayerModel* model = &mModels[i][j];
            if (model->mBody.mModel)
                model->mBody.mModel->SetTextures(0);
            if (model->mSelected->mModel) {
                model->mSelected->mModel->SetTextures(0);
                if (i == 0)
                    model->mSelected->Clear();
            }
            model->mOwner = 0;
            model->mRefCount = 0;
        }
    }
    for (i = 0; i < mBufferCount; i++)
        mBuffers[i].Release();
    for (i = 0; i < kHighDetailCount; i++) {
        DELETE_AND_CLEAR(mStagingHandles[i].mLoader);
    }
}

// Reserves staging images and both blocks of each packed cache entry.
void cPackedAssetCache::AllocateBuffers(int useSmallCache)
{
    int stagingCount = sModelCounts[0];
    int memoryClass = GetResourceMemoryPools()->GetMappedMemoryClass(1);
    int index;
    for (index = 0; index < stagingCount; ++index) {
        mStagingHandles[index].mImage = MEM_allocz("Uncompressed High Head", 55000, memoryClass | 0x400);
        if (!mStagingHandles[index].mImage)
            mStagingHandles[index].mImage = MEM_alloc("Uncompressed High Head", 55000, mb_default | 0x400);
    }

    mBufferCount = useSmallCache ? 10 : 35;
    mBuffers = new ((cMemHeap*)0) cPackedAssetBuffer[mBufferCount];

    for (index = 0; index < mBufferCount; ++index)
        mBuffers[index].AllocateFirstBlock();
    for (index = 0; index < mBufferCount; ++index)
        mBuffers[index].AllocateSecondBlock();
}

// Releases the staging images and packed blocks before removing the backing array.
void cPackedAssetCache::ReleaseBuffers()
{
    int index = 0;
    while (index < mBufferCount)
        mBuffers[index++].Release();

    int stagingCount = sModelCounts[0];
    for (index = 0; index < stagingCount; ++index) {
        MEM_free(mStagingHandles[index].mImage);
        mStagingHandles[index].mImage = 0;
    }

    mBufferCount = 0;
    if (mBuffers) {
        delete[] mBuffers;
        mBuffers = 0;
    }
}

// Loads the bodies of a detail level. The first level's file has the skeleton as well.
void cPackedAssetCache::LoadBodies(int count, int level, ResourceLoaderHandle* handle, const char* name)
{
    char path[64];
    int size = 0;
    sprintf(path, "%s.ord", name);
    handle->mImage = LoadResource(path, 0x400, 1, &size);
    handle->mArchive = 1;
    sprintf(path, "%s.orl", name);
    void* relocations = LoadResource(path, 0x500, 2, 0);
    handle->mLoader = new EAGL::DynamicLoader(handle->mImage, size, relocations, false, FindRenderVariable);
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    for (int i = 0; i < count; i++) {
        cPlayerModel* model = &mModels[level][i];
        handle->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
        EAGL::Model* body = (EAGL::Model*)symbol.data;
        model->mBody.SetModel(body);
        model->mBody.FindGroups(gModelPartNames, kBodyPartCount, 0);
        LightModel(body);
    }
    if (level == 0) {
        cAssetSkeletonCache* skeletons = gAssetManager->GetSkeletonCache();
        skeletons->FindSkeleton(*handle->mLoader);
        skeletons->FindBones(*handle->mLoader);
    }
    handle->mLoader->Release();
    ReleaseResourceArchiveBuffer(relocations, 2);
}

// Loads the bodies of every detail level.
void cPackedAssetCache::LoadBodies()
{
    for (int level = 0; level < kModelLevelCount; level++) {
        if (sModelCounts[level] > 0)
            LoadBodies(sModelCounts[level], level, &mBodyHandles[level], sBodyNames[level]);
    }
}

// Loads the two models that cast the players' shadows. The first is for the nearest detail level.
void cPackedAssetCache::LoadShadows()
{
    int i;
    for (i = 0; i < kShadowCount; i++)
        mShadows[i].Load(&mShadowHandles[i], sShadowNames[i], gModelPartNames, kBodyPartCount);
    for (i = 0; i < kModelLevelCount; i++) {
        for (int j = 0; j < sModelCounts[i]; j++) {
            if (i == 0)
                mModels[i][j].mShadowModel = &mShadows[0];
            else
                mModels[i][j].mShadowModel = &mShadows[1];
        }
    }
}

// Loads every model that stays in memory.
void cPackedAssetCache::LoadModels()
{
    LoadBodies();
    LoadShadows();
    LoadHeads();
    gAssetManager->GetSkeletonCache()->LoadBoneProfiles();
}

// Called after the players' light has changed, with every body and head. The routine that gets them is empty.
void cPackedAssetCache::LightModels()
{
    for (int level = 0; level < kModelLevelCount; level++) {
        if (mModels[level]) {
            for (int i = 0; i < sModelCounts[level]; i++) {
                LightModel(mModels[level][i].mBody.mModel);
                if (mModels[level][i].mSelected->mModel)
                    LightModel(mModels[level][i].mSelected->mModel);
            }
        }
    }
}

// Gives a player a model at a detail level: the one that was made for the same looks, or else one
// that is free, or else the one that was drawn longest ago. When there is none the next level is
// tried. The level after the last counts as found, without a model.
cPlayerModel* cPackedAssetCache::GetPlayerModel(cPlayer* player, int level, const AssetTextureKey* key)
{
    ModelTextureId id;
    cPlayerModel* found = 0;
    bool isFound = false;
    bool isNew = false;
    if (level == kModelLevelCount) {
        isFound = true;
        isNew = false; // as it is already, here and in the loop
    }
    cPlayerModel* unused = 0;
    cPlayerModel* oldest = 0;
    int oldestFrame = gFrameCount - 1;
    if (!isFound) {
        id.Set(key);
        for (int i = 0; i < sModelCounts[level]; i++) {
            cPlayerModel* model = &mModels[level][i];
            if (!model->mUnk464) {
                if (model->mOwner == player && model->mTextureId == id) {
                    found = model;
                    isNew = false;
                    isFound = true;
                    break;
                }
                if (!model->mRefCount && model->mLastDrawn < gFrameCount - 1) {
                    unused = model;
                } else if (model->mLastDrawn < oldestFrame) {
                    oldestFrame = model->mLastDrawn;
                    oldest = model;
                }
            }
        }
        if (!isFound) {
            if (unused) {
                if (unused->mOwner)
                    unused->mOwner->ClearModel(unused);
                unused->SetFaceTexture(0);
                found = unused;
                isFound = true;
                isNew = true;
            } else if (oldest) {
                if (oldest->mOwner)
                    oldest->mOwner->ClearModel(oldest);
                oldest->SetFaceTexture(0);
                found = oldest;
                isFound = true;
                isNew = true;
            }
            if (!isFound) {
                int next = level + 1;
                if (next == kModelLevelCount)
                    found = 0;
                else
                    found = GetPlayerModel(player, next, key);
            }
        }
    }
    if (found) {
        found->mTextureId = id;
        found->mOwner = player;
        found->mLastDrawn = gFrameCount;
        if (isNew && found->mPriority == 0)
            LoadHead(key->mSeries, key, found, 0);
    }
    return found;
}

// A new packed record starts without any allocated blocks.
cPackedAssetBuffer::cPackedAssetBuffer()
{
    mFirstPackedBlock = 0;
    mSecondPackedBlock = 0;
    mSeries = 0;
    mLoadedFrame = 0;
}

// Expand the second block into newly allocated storage and optionally return its byte count.
void* cPackedAssetBuffer::UnpackSecond(cMemHeap* heapSelector, int* size)
{
    const void* source = mSecondPackedBlock;
    int unpackedSize = unpacksize(source);
    char* destination = new (heapSelector) char[unpackedSize];
    unpack(source, destination);
    if (size)
        *size = unpackedSize;
    return destination;
}

// Expand into caller storage and write it back for readers outside the CPU cache.
void cPackedAssetBuffer::UnpackFirst(void* destination, int* size)
{
    const void* source = mFirstPackedBlock;
    int unpackedSize = unpacksize(source);
    unpack(source, destination);
    DCStoreRange(destination, unpackedSize);
    if (size)
        *size = unpackedSize;
}

// Allocates packed resource storage, falling back to the default memory class.
extern "C" void* AllocatePackedResourceStorage(const char* name, int size)
{
    int heap = GetArchiveMemoryClassId(GetArchiveMemoryClass()) | 0x400;
    void* storage = MEM_allocz(name, size, heap);
    if (!storage)
        storage = MEM_alloc(name, size, heap);
    if (!storage)
        storage = MEM_alloc(name, size, heap);
    if (!storage)
        storage = MEM_alloc(name, size, mb_default | 0x400);
    return storage;
}

// Reserve the larger packed block and reset its record state.
void cPackedAssetBuffer::AllocateFirstBlock()
{
    mFirstPackedBlock = (char*)AllocatePackedResourceStorage("hi head comp data", 31000);
    mSeries = 0;
    mLoadedFrame = 0;
}

// Reserve the companion packed block and reset its record state.
void cPackedAssetBuffer::AllocateSecondBlock()
{
    mSecondPackedBlock = (char*)AllocatePackedResourceStorage("hi head comp syms", 4000);
    mSeries = 0;
    mLoadedFrame = 0;
}

// Release both owned allocations before this packed record can be reused.
void cPackedAssetBuffer::Release()
{
    MEM_free(mFirstPackedBlock);
    mFirstPackedBlock = 0;
    MEM_free(mSecondPackedBlock);
    mSecondPackedBlock = 0;
}

// Fill the first packed block and release the temporary file buffer.
void cPackedAssetBuffer::LoadFirstBlock(const char* fileName)
{
    int size = 0;
    char* data = (char*)LoadResource(fileName, 0, 14, &size);
    memcpy(mFirstPackedBlock, data, size);
    ::operator delete(data);
}

// Fill the second packed block and release the temporary file buffer.
void cPackedAssetBuffer::LoadSecondBlock(const char* fileName)
{
    int size = 0;
    char* data = (char*)LoadResource(fileName, 0, 14, &size);
    memcpy(mSecondPackedBlock, data, size);
    ::operator delete(data);
}

// Loads the heads of the levels that share a few. There is one more of each for a face in the style of
// the 2004 game.
void cPackedAssetCache::LoadHeads()
{
    for (int level = 1; level < kModelLevelCount; level++) {
        if (sModelCounts[level] > 0)
            LoadHeads(sModelCounts[level], level, &mHeadHandles[level], sHeadNames[level],
                      &mHead2004Handles[level], sHead2004Names[level]);
    }
}

void cPackedAssetCache::LoadHeads(int count, int level, ResourceLoaderHandle* handle, const char* name,
                                  ResourceLoaderHandle* handle2004, const char* name2004)
{
    int i = 0;
    char path[64] = "";
    int size = 0;
    sprintf(path, "%s.ord", name);
    handle->mImage = LoadResource(path, 0x400, 1, &size);
    handle->mArchive = 1;
    sprintf(path, "%s.orl", name);
    void* relocations = LoadResource(path, 0x500, 2, 0);
    DELETE_AND_CLEAR(handle->mLoader);
    handle->mLoader = new EAGL::DynamicLoader(handle->mImage, size, relocations, false, FindRenderVariable);
    sprintf(path, "%s.ord", name2004);
    handle2004->mImage = LoadResource(path, 0x400, 1, &size);
    handle2004->mArchive = 1;
    sprintf(path, "%s.orl", name2004);
    void* relocations2004 = LoadResource(path, 0x500, 2, 0);
    DELETE_AND_CLEAR(handle2004->mLoader);
    handle2004->mLoader = new EAGL::DynamicLoader(handle2004->mImage, size, relocations2004, false, FindRenderVariable);
    RefreshHeapFreeSpaceSamples();
    int index = 0;
    int index2004 = 0;
    for (i = 0; i < count; i++) {
        cPlayerModel* model = &mModels[level][i];
        EAGL::DynamicLoader::Symbol symbol;
        handle->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
        EAGL::Model* head = (EAGL::Model*)symbol.data;
        model->mHead.SetModel(head);
        model->mHead.FindGroups(&gHairPartName, kHeadPartCount, 0);
        LightModel(head);
        EAGL::DynamicLoader::Symbol symbol2004;
        handle2004->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index2004, symbol2004);
        EAGL::Model* head2004 = (EAGL::Model*)symbol2004.data;
        model->mHead2004.SetModel(head2004);
        model->mHead2004.FindGroups(&gHairPartName, kHeadPartCount, 0);
        LightModel(head2004);
        FindHeadPoints(&mModels[level][i]);
    }
    handle->mLoader->Release();
    ReleaseResourceArchiveBuffer(relocations, 2);
    handle2004->mLoader->Release();
    ReleaseResourceArchiveBuffer(relocations2004, 2);
}

// Unpacks a player's own head into a model of the nearest detail level. The key isn't used, and the text
// that is written at the end isn't read.
void cPackedAssetCache::UnpackHead(const AssetTextureKey*, cPackedAssetBuffer* buffer, cPlayerModel* model)
{
    ResourceLoaderHandle* handle = &mStagingHandles[model->mIndex];
    DELETE_AND_CLEAR(handle->mLoader);
    int size = 0;
    buffer->UnpackFirst(handle->mImage, &size);
    int relocationSize = 0;
    char* relocations = (char*)buffer->UnpackSecond((cMemHeap*)0x100, &relocationSize);
    handle->mLoader = new EAGL::DynamicLoader(handle->mImage, size, relocations, false, FindRenderVariable);
    RefreshHeapFreeSpaceSamples();
    int index = 0;
    EAGL::DynamicLoader::Symbol symbol;
    handle->mLoader->GetNextSymbol(EAGL::DynamicLoader::ModelType, index, symbol);
    EAGL::Model* head = (EAGL::Model*)symbol.data;
    model->mSelected->SetModel(head);
    LightModel(head);
    model->mSelected->FindGroups(&gHairPartName, kHeadPartCount, 0);
    FindHeadPoints(model);
    handle->mLoader->Release();
    delete[] relocations;
    char text[64];
    float unused = 0.0f;
    sprintf(text, "%f", unused);
}

// Puts the eyes and the hat of a model without them at its middle.
#define CLEAR_HEAD_POINTS(points) \
    points[0].x = 0.0f; \
    points[0].y = 0.0f; \
    points[0].z = 0.0f; \
    points[1].x = 0.0f; \
    points[1].y = 0.0f; \
    points[1].z = 0.0f; \
    points[2].x = 1.0f; \
    points[2].y = 1.0f; \
    points[2].z = 1.0f; \
    points[3].x = 0.0f; \
    points[3].y = 0.0f; \
    points[3].z = 0.0f

// Finds where the eyes and the hat are on a model's head. Only the nearest detail level has them.
void cPackedAssetCache::FindHeadPoints(cPlayerModel* model)
{
    COORD3* points = model->mHeadPoints;
    switch (model->mPriority) {
    case 0: {
        EAGL::DynamicLoader* loader = mStagingHandles[model->mIndex].mLoader;
        int index = 0;
        EAGLAnim::Skeleton* skeleton = 0;
        void* address = 0;
        if (loader->GetNextAddr(EAGL::DynamicLoader::SkeletonType, index, address))
            skeleton = (EAGLAnim::Skeleton*)address;
        if (skeleton) {
            void* bone = 0;
            EAGLAnim::Skeleton::StillPose pose;
            if (!loader->GetAddr(EAGL::DynamicLoader::BoneType, "FBXdummyNode.leftEyePosition", bone)) {
                points[0].x = 0.0f;
                points[0].y = 0.0f;
                points[0].z = 0.0f;
            } else {
                skeleton->GetBoneStillPose(*(int*)bone, &pose);
                points[0].x = pose.translation.x;
                points[0].y = pose.translation.y;
                points[0].z = pose.translation.z;
            }
            if (!loader->GetAddr(EAGL::DynamicLoader::BoneType, "FBXdummyNode.rightEyePosition", bone)) {
                points[1].x = 0.0f;
                points[1].y = 0.0f;
                points[1].z = 0.0f;
            } else {
                skeleton->GetBoneStillPose(*(int*)bone, &pose);
                points[1].x = pose.translation.x;
                points[1].y = pose.translation.y;
                points[1].z = pose.translation.z;
            }
            if (!loader->GetAddr(EAGL::DynamicLoader::BoneType, "FBXdummyNode.hatPosition", bone)) {
                points[2].x = 1.0f;
                points[2].y = 1.0f;
                points[2].z = 1.0f;
                points[3].x = 0.0f;
                points[3].y = 0.0f;
                points[3].z = 0.0f;
            } else {
                skeleton->GetBoneStillPose(*(int*)bone, &pose);
                points[2].x = pose.scale.x;
                points[2].y = pose.scale.y;
                points[2].z = pose.scale.z;
                points[3].x = pose.translation.x;
                points[3].y = pose.translation.y;
                points[3].z = pose.translation.z;
            }
        } else {
            CLEAR_HEAD_POINTS(points);
        }
        break;
    }
    case 1:
        CLEAR_HEAD_POINTS(points);
        break;
    case 2:
        CLEAR_HEAD_POINTS(points);
        break;
    case 3:
        CLEAR_HEAD_POINTS(points);
        break;
    }
}

// Packs what a player's pictures depend on.
void ModelTextureId::Set(const AssetTextureKey* key)
{
    int i = 0;
    mWords[0] = 0;
    mWords[1] = 0;
    mWords[2] = 0;
    mFields.mIsSet = 1;
    mFields.mLongSleeves = key->mLongSleeves;
    mFields.mSocks = key->mSocks & 3;
    if (key->mBatGlove)
        mFields.mBatGlove = 1;
    mFields.mGloveKind = key->mGloveKind & 7;
    mFields.mFieldGloveColour = key->mFieldGloveColour & 7;
    mFields.mIsCatcher = key->mBankCode == kSlotCatcher || key->mBankCode == kSlotBullpenCatcher;
    mFields.mSkinTone = key->mSkinTone & 0xF;
    mFields.mJerseyNumber = key->mJerseyNumber & 0x7F;
    mFields.mTextureSetSlot = key->mTextureSetSlot;
    mFields.mBodyType = key->mBodyType & 3;
    for (i = 0; i < kTextureLayerCount; i++) {
        if (key->mLayerOverride[i].mOn)
            mFields.mLayerOverride |= 1 << i;
    }
    mFields.mShinGuard = key->mShinGuard & 3;
    mFields.mElbowGuard = key->mElbowGuard & 3;
    if (key->mLeftHanded)
        mFields.mLeftHanded = key->mLeftHanded;
    mFields.mNameHash = key->mNameHash;
    mFields.mBankCode = key->mBankCode & 0x1F;
    mFields.mSeries = key->mSeries & 0x1FF;
}

// Selects the series block for the packed texture group.
int GetPackedTextureGroupOffset(int group)
{
    int adjustment = 0;
    if (group != 0) {
        if (group == 1)
            adjustment = 15;
        else if (group == 2)
            adjustment = 30;
    }
    return adjustment;
}

// Names a packed texture using the series block for its category.
void FormatPackedTextureName(char* name, const AssetTextureKey* key)
{
    int series = key->mSeries;
    if (!key->mCategory) {
        int offset = GetPackedTextureGroupOffset(key->mBodyType);
        series += offset - (GENERIC_FACE - 1);
    }
    sprintf(name, "%c%03d", key->mCategory ? 'c' : 'g', series);
}

// Gets a player's head ready: it is read into the packed cache unless it is there already, in place
// of the one that was read longest ago. A model is given the head at once, unless this is ahead of
// time.
void cPackedAssetCache::LoadHead(int series, const AssetTextureKey* key, cPlayerModel* model, int isAhead)
{
    int slot = -1;
    bool isFound = false;
    unsigned char i;
    for (i = 0; i < mBufferCount; i++) {
        if (mBuffers[i].mSeries == series) {
            isFound = true;
            slot = i;
            break;
        }
    }
    if (!isFound) {
        bool hasUnused = false;
        int unused = -1;
        int oldest = -1;
        int oldestFrame = gFrameCount - 1;
        for (i = 0; i < mBufferCount; i++) {
            if (!mBuffers[i].mSeries) {
                unused = i;
                hasUnused = true;
                break;
            }
            if (mBuffers[i].mLoadedFrame < oldestFrame) {
                oldestFrame = mBuffers[i].mLoadedFrame;
                oldest = i;
            }
        }
        if (hasUnused)
            slot = unused;
        else if (oldest != -1)
            slot = oldest;
        else
            return;
        cPackedAssetBuffer* buffer = &mBuffers[slot];
        char name[64] = "";
        char path[64] = "";
        FormatPackedTextureName(name, key);
        strcpy(path, name);
        strcat(path, ".ord");
        buffer->LoadFirstBlock(path);
        strcpy(path, name);
        strcat(path, ".orl");
        buffer->LoadSecondBlock(path);
        buffer->mSeries = series;
        buffer->mLoadedFrame = gFrameCount;
    }
    if (!isAhead)
        UnpackHead(key, &mBuffers[slot], model);
}

// A model that nobody has yet. It shows the head of its own, not the one in the 2004 style.
cPlayerModel::cPlayerModel()
    : mSelected(&mHead), mShadowModel(0), mOwner(0), mLastDrawn(0), mPriority(kModelLevelCount), mUnk464(0), mIndex(0),
      mRefCount(0), mFace(0)
{
    for (int i = 0; i < 6; i++)
        mLastShown[i] = 0;
}

// Keeps the selected model's face slot synchronized with the cached texture.
void cPlayerModel::SetFaceTexture(SHAPE* face)
{
    if (face != mFace) {
        EAGL::Model* model = mSelected->mModel;
        if (model)
            model->SetTexture("face", face);
        mFace = face;
    }
}

// Selects the alternate variant or restores the default variant.
void cPlayerModel::SelectModelVariant(int alternate)
{
    if (alternate)
        mSelected = &mHead2004;
    else
        mSelected = &mHead;
}

// Every bone starts with its own size in every profile.
cAssetSkeletonCache::cAssetSkeletonCache() : mSkeleton(0)
{
    for (int profile = 0; profile < kProfileCount; ++profile) {
        for (int index = 0; index < NUM_SCALED_BONES * 2; ++index)
            mProfiles[profile].mScales[index] = 1.0f;
        for (int bone = 0; bone < NUM_SCALED_BONES; ++bone)
            mProfiles[profile].mIsScaled[bone] = 0;
    }
}

// Drops the Skeleton reference when the cache is destroyed.
cAssetSkeletonCache::~cAssetSkeletonCache()
{
    mSkeleton = 0;
}

int cSkeletonNodes::sShapedNodes[kPoseBoneCount];
signed char cSkeletonNodes::sHips;
signed char cSkeletonNodes::sBat;
signed char cSkeletonNodes::sLConstraint;
signed char cSkeletonNodes::sRConstraint;
signed char cSkeletonNodes::sLEye;
signed char cSkeletonNodes::sREye;
signed char cSkeletonNodes::sHat;
signed char cSkeletonNodes::sHead;
signed char cSkeletonNodes::sNeck;
signed char cSkeletonNodes::sTrajectory;
signed char cSkeletonNodes::sLFoot;
signed char cSkeletonNodes::sRFoot;
signed char cSkeletonNodes::sLHand;
signed char cSkeletonNodes::sRHand;
signed char cSkeletonNodes::sRShin;
signed char cSkeletonNodes::sRLeg;
signed char cSkeletonNodes::sLShin;
signed char cSkeletonNodes::sLLeg;
signed char cSkeletonNodes::sUpperSpine;
signed char cSkeletonNodes::sLowerSpine;
signed char cSkeletonNodes::sRForearm;
signed char cSkeletonNodes::sLForearm;
signed char cSkeletonNodes::sRArm;
signed char cSkeletonNodes::sLArm;
signed char cSkeletonNodes::sMiddleSpine;
signed char cSkeletonNodes::sRCollerBone;
signed char cSkeletonNodes::sRArmTwist;
signed char cSkeletonNodes::sRForearmTwist;
signed char cSkeletonNodes::sLCollerBone;
signed char cSkeletonNodes::sLArmTwist;
signed char cSkeletonNodes::sLForearmTwist;
signed char cSkeletonNodes::sJaw;
signed char cSkeletonNodes::sRThumb;
signed char cSkeletonNodes::sLThumb;
signed char cSkeletonNodes::sRThumbB;
signed char cSkeletonNodes::sLThumbB;
signed char cSkeletonNodes::sRIndex;
signed char cSkeletonNodes::sLIndex;
signed char cSkeletonNodes::sRIndexB;
signed char cSkeletonNodes::sLIndexB;
signed char cSkeletonNodes::sRMiddle;
signed char cSkeletonNodes::sLMiddle;
signed char cSkeletonNodes::sRMiddleB;
signed char cSkeletonNodes::sLMiddleB;
signed char cSkeletonNodes::sRRing;
signed char cSkeletonNodes::sLRing;
signed char cSkeletonNodes::sRRingB;
signed char cSkeletonNodes::sLRingB;

// Whether the numbers of the bones are known.
int gNodesFound = 0;

int gScaledNodes[NUM_SCALED_BONES];

// Finds the number of each bone by its name. Every player has the same skeleton, so once is enough.
void cAssetSkeletonCache::FindBones(const EAGL::DynamicLoader& loader)
{
    if (!gNodesFound) {
        cSkeletonNodes::sHips = FindDummyBoneIndex("Hips", loader);
        cSkeletonNodes::sBat = FindDummyBoneIndex("Bat", loader);
        cSkeletonNodes::sLConstraint = FindDummyBoneIndex("LConstraint", loader);
        cSkeletonNodes::sRConstraint = FindDummyBoneIndex("RConstraint", loader);
        cSkeletonNodes::sLEye = FindDummyBoneIndex("LEye", loader);
        cSkeletonNodes::sREye = FindDummyBoneIndex("REye", loader);
        cSkeletonNodes::sHat = FindDummyBoneIndex("Hat", loader);
        cSkeletonNodes::sHead = FindDummyBoneIndex("Head", loader);
        cSkeletonNodes::sNeck = FindDummyBoneIndex("Neck", loader);
        cSkeletonNodes::sTrajectory = FindDummyBoneIndex("Trajectory", loader);
        cSkeletonNodes::sLFoot = FindDummyBoneIndex("LFoot", loader);
        cSkeletonNodes::sRFoot = FindDummyBoneIndex("RFoot", loader);
        cSkeletonNodes::sLHand = FindDummyBoneIndex("LHand", loader);
        cSkeletonNodes::sRHand = FindDummyBoneIndex("RHand", loader);
        cSkeletonNodes::sRShin = FindDummyBoneIndex("RShin", loader);
        cSkeletonNodes::sRLeg = FindDummyBoneIndex("RLeg", loader);
        cSkeletonNodes::sLShin = FindDummyBoneIndex("LShin", loader);
        cSkeletonNodes::sLLeg = FindDummyBoneIndex("LLeg", loader);
        cSkeletonNodes::sUpperSpine = FindDummyBoneIndex("UpperSpine", loader);
        cSkeletonNodes::sLowerSpine = FindDummyBoneIndex("LowerSpine", loader);
        cSkeletonNodes::sRForearm = FindDummyBoneIndex("RForearm", loader);
        cSkeletonNodes::sLForearm = FindDummyBoneIndex("LForearm", loader);
        cSkeletonNodes::sRArm = FindDummyBoneIndex("RArm", loader);
        cSkeletonNodes::sLArm = FindDummyBoneIndex("LArm", loader);
        cSkeletonNodes::sMiddleSpine = FindDummyBoneIndex("MiddleSpine", loader);
        cSkeletonNodes::sRCollerBone = FindDummyBoneIndex("RCollerBone", loader);
        cSkeletonNodes::sRArmTwist = FindDummyBoneIndex("RArmTwist", loader);
        cSkeletonNodes::sRForearmTwist = FindDummyBoneIndex("RForearmTwist", loader);
        cSkeletonNodes::sLCollerBone = FindDummyBoneIndex("LCollerBone", loader);
        cSkeletonNodes::sLArmTwist = FindDummyBoneIndex("LArmTwist", loader);
        cSkeletonNodes::sLForearmTwist = FindDummyBoneIndex("LForearmTwist", loader);
        cSkeletonNodes::sJaw = FindDummyBoneIndex("Jaw", loader);
        cSkeletonNodes::sRThumb = FindDummyBoneIndex("RThumb", loader);
        cSkeletonNodes::sLThumb = FindDummyBoneIndex("LThumb", loader);
        cSkeletonNodes::sRThumbB = FindDummyBoneIndex("RThumbB", loader);
        cSkeletonNodes::sLThumbB = FindDummyBoneIndex("LThumbB", loader);
        cSkeletonNodes::sRIndex = FindDummyBoneIndex("RIndex", loader);
        cSkeletonNodes::sLIndex = FindDummyBoneIndex("LIndex", loader);
        cSkeletonNodes::sRIndexB = FindDummyBoneIndex("RIndexB", loader);
        cSkeletonNodes::sLIndexB = FindDummyBoneIndex("LIndexB", loader);
        cSkeletonNodes::sRMiddle = FindDummyBoneIndex("RMiddle", loader);
        cSkeletonNodes::sLMiddle = FindDummyBoneIndex("LMiddle", loader);
        cSkeletonNodes::sRMiddleB = FindDummyBoneIndex("RMiddleB", loader);
        cSkeletonNodes::sLMiddleB = FindDummyBoneIndex("LMiddleB", loader);
        cSkeletonNodes::sRRing = FindDummyBoneIndex("RRing", loader);
        cSkeletonNodes::sLRing = FindDummyBoneIndex("LRing", loader);
        cSkeletonNodes::sRRingB = FindDummyBoneIndex("RRingB", loader);
        cSkeletonNodes::sLRingB = FindDummyBoneIndex("LRingB", loader);

        gScaledNodes[SCALED_HIPS] = cSkeletonNodes::sHips;
        gScaledNodes[SCALED_LOWER_SPINE] = cSkeletonNodes::sLowerSpine;
        gScaledNodes[SCALED_MIDDLE_SPINE] = cSkeletonNodes::sMiddleSpine;
        gScaledNodes[SCALED_UPPER_SPINE] = cSkeletonNodes::sUpperSpine;
        gScaledNodes[SCALED_R_COLLER_BONE] = cSkeletonNodes::sRCollerBone;
        gScaledNodes[SCALED_R_ARM] = cSkeletonNodes::sRArm;
        gScaledNodes[SCALED_R_ARM_TWIST] = cSkeletonNodes::sRArmTwist;
        gScaledNodes[SCALED_R_FOREARM] = cSkeletonNodes::sRForearm;
        gScaledNodes[SCALED_R_FOREARM_TWIST] = cSkeletonNodes::sRForearmTwist;
        gScaledNodes[SCALED_L_COLLER_BONE] = cSkeletonNodes::sLCollerBone;
        gScaledNodes[SCALED_L_ARM] = cSkeletonNodes::sLArm;
        gScaledNodes[SCALED_L_ARM_TWIST] = cSkeletonNodes::sLArmTwist;
        gScaledNodes[SCALED_L_FOREARM] = cSkeletonNodes::sLForearm;
        gScaledNodes[SCALED_L_FOREARM_TWIST] = cSkeletonNodes::sLForearmTwist;
        gScaledNodes[SCALED_R_LEG] = cSkeletonNodes::sRLeg;
        gScaledNodes[SCALED_R_SHIN] = cSkeletonNodes::sRShin;
        gScaledNodes[SCALED_L_LEG] = cSkeletonNodes::sLLeg;
        gScaledNodes[SCALED_L_SHIN] = cSkeletonNodes::sLShin;
        gScaledNodes[SCALED_NECK] = cSkeletonNodes::sNeck;
        gScaledNodes[SCALED_HEAD] = cSkeletonNodes::sHead;
        gScaledNodes[SCALED_JAW] = cSkeletonNodes::sJaw;
        gScaledNodes[SCALED_L_FOOT] = cSkeletonNodes::sLFoot;
        gScaledNodes[SCALED_R_FOOT] = cSkeletonNodes::sRFoot;
        gScaledNodes[SCALED_R_THUMB] = cSkeletonNodes::sRThumb;
        gScaledNodes[SCALED_L_THUMB] = cSkeletonNodes::sLThumb;
        gScaledNodes[SCALED_R_THUMB_B] = cSkeletonNodes::sRThumbB;
        gScaledNodes[SCALED_L_THUMB_B] = cSkeletonNodes::sLThumbB;
        gScaledNodes[SCALED_R_INDEX] = cSkeletonNodes::sRIndex;
        gScaledNodes[SCALED_L_INDEX] = cSkeletonNodes::sLIndex;
        gScaledNodes[SCALED_R_INDEX_B] = cSkeletonNodes::sRIndexB;
        gScaledNodes[SCALED_L_INDEX_B] = cSkeletonNodes::sLIndexB;
        gScaledNodes[SCALED_R_MIDDLE] = cSkeletonNodes::sRMiddle;
        gScaledNodes[SCALED_L_MIDDLE] = cSkeletonNodes::sLMiddle;
        gScaledNodes[SCALED_R_MIDDLE_B] = cSkeletonNodes::sRMiddleB;
        gScaledNodes[SCALED_L_MIDDLE_B] = cSkeletonNodes::sLMiddleB;
        gScaledNodes[SCALED_R_RING] = cSkeletonNodes::sRRing;
        gScaledNodes[SCALED_L_RING] = cSkeletonNodes::sLRing;
        gScaledNodes[SCALED_R_RING_B] = cSkeletonNodes::sRRingB;
        gScaledNodes[SCALED_L_RING_B] = cSkeletonNodes::sLRingB;
        gScaledNodes[SCALED_R_HAND] = cSkeletonNodes::sRHand;
        gScaledNodes[SCALED_L_HAND] = cSkeletonNodes::sLHand;
        gNodesFound = 1;
    }
}

// Binds the Skeleton exported by the resource used to populate the cache.
void cAssetSkeletonCache::FindSkeleton(const EAGL::DynamicLoader& loader)
{
    int index = 0;
    void* skeleton;
    loader.GetNextAddr(EAGL::DynamicLoader::SkeletonType, index, skeleton);
    mSkeleton = static_cast<EAGLAnim::Skeleton*>(skeleton);
}

// Reads how thick the bones of each kind of body are. The file has a line for each profile after the created players'. The
// two arms and the two legs share their columns, and so do all the fingers.
void cAssetSkeletonCache::LoadBoneProfiles()
{
    enum { kColumns = 27 };

    int row = 0; // The loop over the lines starts it again.
    int column;
    char* data = (char*)LoadResource("models/profiles/bones.csv", 0x100, 2, 0);
    const char* cursor = data;
    unsigned int remaining = strlen(data);
    const char* heading = 0;
    for (column = 0; column < kColumns - 1; ++column)
        ReadDelimitedToken(&cursor, &heading, &remaining, ',');
    ReadDelimitedToken(&cursor, &heading, &remaining, '\n');
    for (row = kFirstFileProfile; row < kProfileCount; ++row) {
        float values[NUM_SCALED_BONES * 2]; // Room for every scale, though the file gives only 27.
        for (column = 0; column < kColumns - 1; ++column)
            ReadDelimitedFloat(&cursor, &remaining, &values[column], ',');
        ReadDelimitedFloat(&cursor, &remaining, &values[kColumns - 1], '\n');

        mProfiles[row].mScales[SCALED_HIPS * 2] = values[0];
        mProfiles[row].mScales[SCALED_HIPS * 2 + 1] = values[1];
        mProfiles[row].mScales[SCALED_LOWER_SPINE * 2] = values[2];
        mProfiles[row].mScales[SCALED_LOWER_SPINE * 2 + 1] = values[3];
        mProfiles[row].mScales[SCALED_MIDDLE_SPINE * 2] = values[4];
        mProfiles[row].mScales[SCALED_MIDDLE_SPINE * 2 + 1] = values[5];
        mProfiles[row].mScales[SCALED_UPPER_SPINE * 2] = values[6];
        mProfiles[row].mScales[SCALED_UPPER_SPINE * 2 + 1] = values[7];
        mProfiles[row].mScales[SCALED_R_COLLER_BONE * 2] = values[10];
        mProfiles[row].mScales[SCALED_R_COLLER_BONE * 2 + 1] = values[11];
        mProfiles[row].mScales[SCALED_R_ARM * 2] = values[12];
        mProfiles[row].mScales[SCALED_R_ARM * 2 + 1] = values[13];
        mProfiles[row].mScales[SCALED_R_ARM_TWIST * 2] = values[12];
        mProfiles[row].mScales[SCALED_R_ARM_TWIST * 2 + 1] = values[13];
        mProfiles[row].mScales[SCALED_R_FOREARM * 2] = values[14];
        mProfiles[row].mScales[SCALED_R_FOREARM * 2 + 1] = values[15];
        mProfiles[row].mScales[SCALED_R_FOREARM_TWIST * 2] = values[16];
        mProfiles[row].mScales[SCALED_R_FOREARM_TWIST * 2 + 1] = values[17];
        mProfiles[row].mScales[SCALED_L_COLLER_BONE * 2] = values[10];
        mProfiles[row].mScales[SCALED_L_COLLER_BONE * 2 + 1] = values[11];
        mProfiles[row].mScales[SCALED_L_ARM * 2] = values[12];
        mProfiles[row].mScales[SCALED_L_ARM * 2 + 1] = values[13];
        mProfiles[row].mScales[SCALED_L_ARM_TWIST * 2] = values[12];
        mProfiles[row].mScales[SCALED_L_ARM_TWIST * 2 + 1] = values[13];
        mProfiles[row].mScales[SCALED_L_FOREARM * 2] = values[14];
        mProfiles[row].mScales[SCALED_L_FOREARM * 2 + 1] = values[15];
        mProfiles[row].mScales[SCALED_L_FOREARM_TWIST * 2] = values[16];
        mProfiles[row].mScales[SCALED_L_FOREARM_TWIST * 2 + 1] = values[17];
        mProfiles[row].mScales[SCALED_R_LEG * 2] = values[18];
        mProfiles[row].mScales[SCALED_R_LEG * 2 + 1] = values[19];
        mProfiles[row].mScales[SCALED_R_SHIN * 2] = values[20];
        mProfiles[row].mScales[SCALED_R_SHIN * 2 + 1] = values[21];
        mProfiles[row].mScales[SCALED_L_LEG * 2] = values[18];
        mProfiles[row].mScales[SCALED_L_LEG * 2 + 1] = values[19];
        mProfiles[row].mScales[SCALED_L_SHIN * 2] = values[20];
        mProfiles[row].mScales[SCALED_L_SHIN * 2 + 1] = values[21];
        mProfiles[row].mScales[SCALED_NECK * 2] = values[8];
        mProfiles[row].mScales[SCALED_NECK * 2 + 1] = values[9];
        mProfiles[row].mScales[SCALED_HEAD * 2] = 1.0f;
        mProfiles[row].mScales[SCALED_HEAD * 2 + 1] = 1.0f;
        mProfiles[row].mScales[SCALED_JAW * 2] = 1.0f;
        mProfiles[row].mScales[SCALED_JAW * 2 + 1] = 1.0f;
        mProfiles[row].mScales[SCALED_L_FOOT * 2] = 1.0f;
        mProfiles[row].mScales[SCALED_L_FOOT * 2 + 1] = values[22];
        mProfiles[row].mScales[SCALED_R_FOOT * 2] = 1.0f;
        mProfiles[row].mScales[SCALED_R_FOOT * 2 + 1] = values[22];
        mProfiles[row].mScales[SCALED_R_THUMB * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_THUMB * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_THUMB * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_THUMB * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_THUMB_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_THUMB_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_THUMB_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_THUMB_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_INDEX * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_INDEX * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_INDEX * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_INDEX * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_INDEX_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_INDEX_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_INDEX_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_INDEX_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_MIDDLE * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_MIDDLE * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_MIDDLE * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_MIDDLE * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_MIDDLE_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_MIDDLE_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_MIDDLE_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_MIDDLE_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_RING * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_RING * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_RING * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_RING * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_RING_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_R_RING_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_L_RING_B * 2] = values[25];
        mProfiles[row].mScales[SCALED_L_RING_B * 2 + 1] = values[26];
        mProfiles[row].mScales[SCALED_R_HAND * 2] = values[23];
        mProfiles[row].mScales[SCALED_R_HAND * 2 + 1] = values[24];
        mProfiles[row].mScales[SCALED_L_HAND * 2] = values[23];
        mProfiles[row].mScales[SCALED_L_HAND * 2 + 1] = values[24];

        for (int bone = 0; bone < NUM_SCALED_BONES; ++bone) {
            if (mProfiles[row].mScales[bone * 2] != 1.0f || mProfiles[row].mScales[bone * 2 + 1] != 1.0f)
                mProfiles[row].mIsScaled[bone] = 1;
            else
                mProfiles[row].mIsScaled[bone] = 0;
        }
    }
    // EA's mistake: the file came from archive 2. With only archive 1 in memory, the buffer is never freed.
    ReleaseResourceArchiveBuffer(data, 1);
}

// Copies the bone profiles of the created players out of the database. Each scale there goes for both directions.
void cAssetSkeletonCache::LoadCreatedPlayerProfiles()
{
    cDatabaseTableManager* database = gDatabase;
    for (int player = 0; player < NUM_CREATED_PLAYERS; ++player) {
        int bank = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_BONEPROFILE, GetCreatedPlayerKey(player));
        for (int bone = 0; bone < NUM_SCALED_BONES; ++bone) {
            mProfiles[bank + 1].mIsScaled[bone] = 0;
            float scale = database->GetBankValue(bank, bone);
            gAssetManager->SetBoneScale(bank + 1, bone, kScaleY, scale);
            gAssetManager->SetBoneScale(bank + 1, bone, kScaleZ, scale);
        }
    }
}

// Reads the index saved for the named exporter dummy bone.
int cAssetSkeletonCache::FindDummyBoneIndex(const char* name, const EAGL::DynamicLoader& loader)
{
    char qualifiedName[128];
    strcpy(qualifiedName, "FBXdummyNode.");
    strcat(qualifiedName, name);
    void* bone;
    loader.GetAddr(EAGL::DynamicLoader::BoneType, qualifiedName, bone);
    int result = -1;
    if (bone)
        result = *static_cast<int*>(bone);
    return result;
}

// Supplies a bone profile for the drawing of a player.
cAssetSkeletonCache::BoneProfile* cAssetSkeletonCache::GetBoneProfile(int index)
{
    return &mProfiles[index];
}

// The number that stands for no bone.
signed char gNoNode = -2;
