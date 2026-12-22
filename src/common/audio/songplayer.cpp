// The songs of the menus and minigames. Nine of them play one after another in a shuffled order. The file's
// name is ours.
#include "common/ai/general/gameevent.h"
#include "common/audio/audio.h"

extern "C" int SNDover(int handle);
extern "C" int SNDstop(int handle);

// The jukebox shows the name of the song when it hears this.
class cNewSongEvent : public cGameEvent
{
public:
    cNewSongEvent(int song) : cGameEvent(AUDIOEVENT_NEW_FE_SONG_STARTING), mSong(song) {}
    virtual ~cNewSongEvent() {}

    int mSong; // From gSongIds.
};

// The songs start in a new order each time the game is switched on.
SongPlayer::SongPlayer() : mVolume(127), mEnabled(false), mPosition(0)
{
    mUpdates = 0;
    mState = AUDIO_STATE_NONE;
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mModeStates[i] = AUDIO_STATE_NONE;
    }
    for (int i = 0; i < NUM_SONGS; i++) {
        mOrder[i] = i;
        mSongs[i].mState = SONG_IDLE;
        mSongs[i].mHandle = -1;
        mSongs[i].mSource = -1;
    }
    ShuffleOrder();
    mCurrentSong = mOrder[mPosition];
}

// Only the bank of the loops goes; Destroy has left the modes.
SongPlayer::~SongPlayer()
{
}

// The song player is made the first time something asks for it.
SongPlayer* SongPlayer::Get()
{
    if (!gSongPlayer) {
        gSongPlayer = new ((cMemHeap*)0) SongPlayer;
    }
    return gSongPlayer;
}

// Nothing is needed before the first mode.
void SongPlayer::Start()
{
}

// Leaves every mode, and goes.
void SongPlayer::Destroy()
{
    if (IsReady() == true) {
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            LeaveMode(i);
        }
    }
    if (gSongPlayer) {
        delete gSongPlayer;
        gSongPlayer = 0;
    }
}

// A mode has nothing to load for the songs.
int SongPlayer::EnterMode(int mode)
{
    if (!mEnabled) {
        mModeStates[mode] = AUDIO_STATE_OFF;
    } else if (mModeStates[mode] < AUDIO_STATE_PARTIAL) {
        mModeStates[mode] = AUDIO_STATE_LOADED;
        mState = AUDIO_STATE_NONE;
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (mModeStates[i] >= AUDIO_STATE_PARTIAL) {
                mState = mModeStates[i];
                break;
            }
        }
    }
    switch (mModeStates[mode]) {
    case AUDIO_STATE_OFF:
        return AUDIO_STATE_OFF;
    case AUDIO_STATE_FAILED:
        return AUDIO_STATE_FAILED;
    case AUDIO_STATE_NONE:
        return AUDIO_STATE_NONE;
    case AUDIO_STATE_PARTIAL:
        return AUDIO_STATE_PARTIAL;
    case AUDIO_STATE_LOADED:
        return AUDIO_STATE_LOADED;
    default:
        return AUDIO_STATE_FAILED;
    }
}

// The songs stay ready while another mode is in use.
void SongPlayer::LeaveMode(int mode)
{
    mModeStates[mode] = AUDIO_STATE_NONE;
    mState = AUDIO_STATE_NONE;
    if (mEnabled == true) {
        for (int i = 0; i < NUM_AUDIO_MODES; i++) {
            if (mModeStates[i] >= AUDIO_STATE_PARTIAL) {
                mState = mModeStates[i];
                break;
            }
        }
    }
}

// Starts the music, unless a song is playing already. A loop takes the place of a song from the disc.
void SongPlayer::Play(int source)
{
    if (IsReady() == true) {
        if (mSongs[mCurrentSong].mState != SONG_PLAYING) {
            if (mSongs[mCurrentSong].mState != SONG_IDLE && source == SONG_SOURCE_STREAM) {
                mPosition = FindNextInOrder();
            }
            if (mSongs[mCurrentSong].mState != SONG_OFF) {
                mCurrentSong = mOrder[mPosition];
                mSongs[mCurrentSong].mState = SONG_STARTING;
                mSongs[mCurrentSong].mSource = source;
                if (source == SONG_SOURCE_LOOP) {
                    Update();
                }
            } else {
                int last = mCurrentSong;
                mCurrentSong = mOrder[mPosition];
                if (mCurrentSong != last) {
                    mSongs[mCurrentSong].mState = SONG_STARTING;
                    mSongs[mCurrentSong].mSource = source;
                    StartCurrentSong();
                } else {
                    Stop(SONG_SOURCE_STREAM);
                }
            }
        } else if (mSongs[mCurrentSong].mSource == SONG_SOURCE_STREAM && source == SONG_SOURCE_LOOP) {
            Stop(SONG_SOURCE_STREAM);
            mSongs[mCurrentSong].mState = SONG_STARTING;
            mSongs[mCurrentSong].mSource = source;
        }
    }
}

// Starts the current song, if that is still to be done.
void SongPlayer::StartCurrentSong()
{
    if (IsReady() == true && mSongs[mCurrentSong].mState == SONG_STARTING) {
        switch (mSongs[mCurrentSong].mSource) {
        case SONG_SOURCE_STREAM:
            StartStream(mCurrentSong);
            break;
        case SONG_SOURCE_LOOP:
            StartLoop(mCurrentSong);
            break;
        }
    }
}

// Plays a song from the disc and tells the menus which one it is. While something else is on the channel,
// that is faded out first.
void SongPlayer::StartStream(int song)
{
    switch (StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC)) {
    case STREAM_STOPPED:
        StreamPlayer::Get()->SetVolume(STREAM_CHANNEL_MUSIC, mVolume, 0);
        mSongs[song].mHandle = StreamPlayer::Get()->PlaySong(song);
        if (mSongs[song].mHandle > -1) {
            mSongs[song].mState = SONG_PLAYING;
            cNewSongEvent event(gSongIds[song]);
            RaiseEvent(this, event.mCode, &event, 0, 0);
        } else {
            mSongs[song].mState = SONG_DONE;
        }
        break;
    case STREAM_PLAYING:
        StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 1000);
        break;
    case STREAM_FADING:
    case STREAM_NO_CHANNEL:
        break;
    }
}

// Loads the bank with the song's loop, if no bank is loaded, and plays it.
void SongPlayer::StartLoop(int song)
{
    mSongs[song].mHandle = -1;
    if (!mLoopBank.IsLoaded()) {
        mLoopBank.Load(gSongFiles[song].mLoop, SoundBank::TYPE_SND, 0, 0);
    }
    if (mLoopBank.IsLoaded() == true) {
        static SNDPLAYOPTS options;
        int bank = mLoopBank.GetHandle();
        SNDplaysetdef(&options);
        options.vol = 0;
        SNDSYS_entercritical();
        mSongs[song].mHandle = SNDBANK_play(bank, 0, &options);
        SNDSYS_leavecritical();
        if (mSongs[song].mHandle >= 0) {
            SNDSYS_entercritical();
            SNDvol(mSongs[song].mHandle, mVolume);
            SNDSYS_leavecritical();
            mSongs[song].mState = SONG_PLAYING;
            return;
        }
    }
    mSongs[song].mState = SONG_DONE;
}

// When a song from the disc is over, goes on with the next in the order.
void SongPlayer::CheckSongEnd()
{
    if (mSongs[mCurrentSong].mSource == SONG_SOURCE_STREAM
        && (StreamPlayer::Get()->GetRequestCount(STREAM_CHANNEL_MUSIC) <= 0
            || StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC) == STREAM_STOPPED)) {
        int next = FindNextInOrder();
        mSongs[mCurrentSong].mState = SONG_DONE;
        mPosition = next;
        mCurrentSong = mOrder[mPosition];
        mSongs[mCurrentSong].mState = SONG_PLAYING;
        cNewSongEvent event(gSongIds[mCurrentSong]);
        RaiseEvent(this, event.mCode, &event, 0, 0);
        mSongs[mCurrentSong].mSource = SONG_SOURCE_STREAM;
        mSongs[mCurrentSong].mHandle = StreamPlayer::Get()->PlaySong(mCurrentSong);
        if (mSongs[mCurrentSong].mHandle <= -1) {
            mSongs[mCurrentSong].mState = SONG_DONE;
        }
    }
}

// Looks for the end of a song only at every tenth update.
void SongPlayer::Update()
{
    if (IsReady() == true) {
        switch (mSongs[mCurrentSong].mState) {
        case SONG_PLAYING:
            mUpdates++;
            if (mUpdates >= 10) {
                CheckSongEnd();
                mUpdates = 0;
            }
            break;
        case SONG_STARTING:
            StartCurrentSong();
            mUpdates = 0;
            break;
        case SONG_STOPPING:
            CheckSongStopped();
            break;
        }
    }
}

// A song that was stopped is done once it can't be heard any more. The loop's bank can go then.
void SongPlayer::CheckSongStopped()
{
    switch (mSongs[mCurrentSong].mSource) {
    case SONG_SOURCE_STREAM:
        if (StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC) == STREAM_STOPPED) {
            mSongs[mCurrentSong].mState = SONG_DONE;
        }
        break;
    case SONG_SOURCE_LOOP:
        SNDSYS_entercritical();
        int isOver = SNDover(mSongs[mCurrentSong].mHandle);
        SNDSYS_leavecritical();
        if (isOver > 0) {
            mSongs[mCurrentSong].mState = SONG_DONE;
            mLoopBank.Unload();
        }
        break;
    }
}

// Stops the music if it comes from the source.
void SongPlayer::Stop(int source)
{
    if (IsReady() == true && mSongs[mCurrentSong].mState == SONG_PLAYING && source == mSongs[mCurrentSong].mSource) {
        mSongs[mCurrentSong].mState = SONG_STOPPING;
        switch (mSongs[mCurrentSong].mSource) {
        case SONG_SOURCE_STREAM:
            StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 0);
            break;
        case SONG_SOURCE_LOOP:
            SNDSYS_entercritical();
            SNDstop(mSongs[mCurrentSong].mHandle);
            SNDSYS_leavecritical();
            break;
        }
    }
}

// Has every place in the order trade songs with one picked by the processor's clock.
void SongPlayer::ShuffleOrder()
{
    int other = GetCycleCount() % NUM_SONGS;
    int song = mOrder[0];
    mOrder[0] = mOrder[other];
    mOrder[other] = song;
    for (int i = 1; i < NUM_SONGS; i++) {
        song = mOrder[i];
        other = GetCycleCount() % NUM_SONGS;
        mOrder[i] = mOrder[other];
        mOrder[other] = song;
    }
}

// The place of the next song that is not switched off, going round to the start. It is the current one when
// there is no other.
int SongPlayer::FindNextInOrder()
{
    for (int i = mPosition + 1; i < NUM_SONGS; i++) {
        if (mSongs[mOrder[i]].mState != SONG_OFF) {
            return i;
        }
    }
    for (int i = 0; i < mPosition; i++) {
        if (mSongs[mOrder[i]].mState != SONG_OFF) {
            return i;
        }
    }
    return mPosition;
}

// Sets the volume of the music, and that of the song that is playing.
void SongPlayer::SetVolume(int percent)
{
    int volume = percent * 127 / 100;
    mVolume = volume > 127 ? 127 : volume < 0 ? 0 : volume;
    if (IsReady() == true && mSongs[mCurrentSong].mState == SONG_PLAYING) {
        switch (mSongs[mCurrentSong].mSource) {
        case SONG_SOURCE_STREAM:
            StreamPlayer::Get()->SetVolume(STREAM_CHANNEL_MUSIC, mVolume, 0);
            break;
        case SONG_SOURCE_LOOP:
            SNDSYS_entercritical();
            SNDvol(mSongs[mCurrentSong].mHandle, mVolume);
            SNDSYS_leavecritical();
            break;
        }
    }
}

// The id that the menus know the current song by.
int SongPlayer::GetCurrentSongId()
{
    return gSongIds[mCurrentSong];
}

// The user has put a song in the list or taken it out. When the song that is on goes, the next one starts.
void SongPlayer::SetSongOn(int song, bool on)
{
    switch (mSongs[song].mState) {
    case SONG_PLAYING:
        if (!on) {
            Stop(SONG_SOURCE_STREAM);
            mSongs[song].mState = SONG_OFF;
            Play(SONG_SOURCE_STREAM);
            StartCurrentSong();
        }
        break;
    case SONG_STARTING:
        if (!on) {
            mPosition = FindNextInOrder();
            mCurrentSong = mOrder[mPosition];
            mSongs[mCurrentSong].mState = SONG_STARTING;
            mSongs[song].mState = SONG_OFF;
        }
        break;
    case SONG_OFF:
        if (on) {
            if (mSongs[mCurrentSong].mState != SONG_PLAYING) {
                mSongs[song].mState = SONG_STARTING;
                mPosition = FindNextInOrder();
                mCurrentSong = mOrder[mPosition];
                Play(SONG_SOURCE_STREAM);
                StartCurrentSong();
            } else {
                mSongs[song].mState = SONG_IDLE;
            }
        }
        break;
    case SONG_IDLE:
    case SONG_UNK2:
    case SONG_STOPPING:
    case SONG_DONE:
    default:
        if (!on) {
            mSongs[song].mState = SONG_OFF;
        }
        break;
    }
}

// Whether the song is in the list.
bool SongPlayer::IsSongOn(int song)
{
    return mSongs[song].mState != SONG_OFF;
}

// Skips the rest of the song.
void SongPlayer::PlayNext(int source)
{
    Stop(SONG_SOURCE_STREAM);
    Play(source);
    StartCurrentSong();
}
