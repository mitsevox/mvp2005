// ondemandmanager.h: loads the pictures that the menus show, such as faces, trophies and stadiums,
// while the screen is already up. cOnDemandManager, cOnDemandFile and AddToLoadQueue are EA's
// names, from the debug messages; the other names are ours, after EA's texts for the types and the
// states (evidence.tsv).
#ifndef ONDEMANDMANAGER_H
#define ONDEMANDMANAGER_H

class cFEShape;
class cFEShapeList;
class cPlayer;
struct HANDLE_def;

// Keeps the picture archives of the disc open and has room for ten pictures at a time. A screen
// asks for a picture by its name and passes the shape that is going to show it; the picture comes
// up when it has arrived. A request for which there is no room waits in a queue.
class cOnDemandManager {
public:
    // What a picture is. Each type has an archive of its own. The reward types are pictures of what
    // can be unlocked, the ballpark types those of owner mode.
    enum eType {
        TYPE_NONE,
        TYPE_FACE,
        TYPE_STADIUM,
        TYPE_WIDE_STADIUM, // the stadiums and the backgrounds for a wide screen
        TYPE_FIELD,
        TYPE_AWARD,
        TYPE_UNIFORM,
        TYPE_LOGO,
        TYPE_BACKGROUND,
        TYPE_WIDE_BACKGROUND,
        TYPE_REWARD_PLAYER,
        TYPE_REWARD_TEAM,
        TYPE_REWARD_STADIUM,
        TYPE_REWARD_UNIFORM,
        TYPE_BALLPARK_UPGRADE,
        TYPE_BALLPARK_SETUP,
        TYPE_BALLPARK_ITEM,
        TYPE_BALLPARK_ATTRACTION,
        TYPE_BALLPARK_VENDOR,
        TYPE_BALLPARK_PROMOTION,
        TYPE_BALLPARK_TICKET
    };

    // How far a picture has come.
    enum eState {
        STATE_NOT_USED,
        STATE_UNUSED_BUFFER, // has memory for a background or a stadium, but no picture
        STATE_ASYNC_BUSY = 3,
        STATE_DISPLAYING, // its shapes are fading in
        STATE_DONE,
        STATE_SCHEDULED_FOR_DELETION
    };

    // Which archives are open.
    enum eMode {
        MODE_CLOSED,
        MODE_MENUS,
        MODE_GAME // only the faces
    };

    // One picture and the shapes that show it.
    class cOnDemandFile {
    public:
        cOnDemandFile();
        virtual ~cOnDemandFile();

        // Starts to load a picture. Without the picture on the disc the shape shows no texture, and
        // the result is false.
        bool Load(int type, const char* name, cFEShape* shape, float fadeSpeed, bool async);
        void RemoveAllShapes();
        // Backgrounds and stadiums keep their memory from one picture to the next.
        void CreateBackgroundBuffer();
        void CreateStadiumBuffer();
        void LoadBackground(const char* name, cFEShape* shape, float fadeSpeed, bool async);
        void LoadStadium(const char* name, cFEShape* shape, float fadeSpeed, bool async);
        void ClearBackground();
        void ClearStadium();
        void DeleteBuffer();
        // The memory goes a few frames later, when nothing draws the picture any more.
        void ScheduleDeletion();
        int FindShape(const cFEShape* shape) const;
        // The shape becomes visible by fadeSpeed a frame.
        void AddShape(cFEShape* shape, float fadeSpeed);
        void RemoveShape(int index);
        // Runs once a frame.
        void Update();
        bool IsUsed() const;
        bool IsBackground() const;
        bool IsStadium() const;
        bool IsScheduledForDeletion() const;
        bool HasBackground() const;
        bool HasStadium() const;
        int GetState() const;
        int GetType() const;
        const char* GetName() const;
        int GetShapeCount() const;
        bool HasShape(int index) const;
        cFEShape* GetShape(int index);
        const cFEShape* GetShape(int index) const;
        float GetFadeSpeed(int index) const;
        void* GetBuffer() const;
        int GetFileRequest() const;
        void Reset();
        void ReleaseBuffer();

    private:
        void Start(const char* name, cFEShape* shape, float fadeSpeed, bool async);
        void ShowShapes();
        void Stop();
        int CreateBuffer(int type, char** buffer);

        char mName[0x400];
        int mType;             // 0x400
        int mState;            // 0x404
        int mShapeCount;       // 0x408
        cFEShape* mShapes[9];  // 0x40C
        float mFadeSpeeds[9];  // 0x430
        bool mAsync;           // 0x454
        int mFileRequest;      // 0x458
        char* mBuffer;         // 0x45C
        int mBufferSize;       // 0x460
        int mDeletionDelay;    // 0x464 in frames
    };

    static cOnDemandManager* Get();

    // Opens or closes archives, so that those of a mode are open.
    void SetMode(int mode);
    void Close();
    void ReleaseFinished();
    void SetFileLimit(int count); // ten at the most
    // The same without the test for how many there can be.
    void StoreFileLimit(int count) { mFileLimit = count; }
    // Runs once a frame.
    void Update();
    // A screen that goes away stops the loading of its pictures.
    void CancelLoads();
    void RemoveShape(cFEShape* shape);
    void RemoveAllFiles();

    // Each looks up the name of a picture and loads it for the shape.
    void LoadFace(cFEShape* shape, cPlayer* player);
    void LoadFaceByKey(cFEShape* shape, unsigned int key);
    void LoadPersonFace(cFEShape* shape, int table, cPlayer* player);
    void LoadPersonFaceByKey(cFEShape* shape, int table, unsigned int key);
    void LoadStadium(cFEShape* shape, const char* name, float fadeSpeed, bool async);
    void LoadField(cFEShape* shape, int stadium);
    void LoadAward(cFEShape* shape, int award);
    int LoadUniforms(cFEShapeList* list, int team);
    void ClearUniforms(cFEShapeList* list);
    void LoadRewardUniform(cFEShape* shape, int reward);
    void LoadRewardPlayer(cFEShape* shape, int reward);
    void LoadRewardTeam(cFEShape* shape, int reward);
    void LoadRewardStadium(cFEShape* shape, int reward);
    void LoadRewardLock(cFEShape* shape, bool master);
    void LoadUpgrade(cFEShape* shape, int part, int level);
    void LoadSetupPart(cFEShape* shape, int part, int level);
    void LoadItem(cFEShape* shape, int item);
    void LoadAttraction(cFEShape* shape, int attraction);
    void LoadVendor(cFEShape* shape, int vendor);
    void LoadVendorItem(cFEShape* shape, int vendor);
    void LoadItemPicture(cFEShape* shape, int item);
    void LoadPromotion(cFEShape* shape, int promotion);
    void LoadTicket(cFEShape* shape, int ticket, int level);
    void LoadBackground(cFEShape* shape, const char* name, float fadeSpeed, bool async);
    void RemoveShapes(const char* name);

    void ClearBackground(const char* name);
    void ClearStadium(const char* name);
    void ClearBackgrounds();
    void ClearStadiums();
    void DeleteBackgroundBuffers();
    void DeleteStadiumBuffers();
    int FindShapeFile(cFEShape* shape);
    int FindFile(const char* name);
    int GetFileState(int file);
    int GetFileState(const char* name);
    int GetBufferSize(int type);

    bool IsCancelling() const { return mCancelling; }

private:
    // A picture that waits until a file is free.
    struct cLoadRequest {
        cLoadRequest() { Clear(); }
        void Clear()
        {
            mType = TYPE_NONE;
            mName[0] = 0;
            mShape = 0;
            mFadeSpeed = 0.0f;
            mAsync = false;
        }

        int mType;
        char mName[0x400];
        cFEShape* mShape; // 0x404
        float mFadeSpeed; // 0x408
        bool mAsync;      // 0x40C
    };

    cOnDemandManager();
    virtual ~cOnDemandManager() {}

    void CloseMenuArchives();
    void ClearLoadQueue();
    void LoadQueue();
    void LoadGeneratedFace(cFEShape* shape, int face, int hairColour, int hairStyle,
                           int facialHair);
    void LoadPhoto(cFEShape* shape, int photo);
    void LoadStaffPhoto(cFEShape* shape, int photo);
    bool FileExists(int type, const char* name);
    void Load(int type, const char* name, cFEShape* shape, float fadeSpeed, bool async);
    void AddToLoadQueue(int type, const char* name, cFEShape* shape, float fadeSpeed, bool async);
    void RemoveFromLoadQueue(int index);
    void ClearShape(cFEShape* shape);
    int FindUnusedFile();
    int FindFileFor(int type);
    int FindBackgroundBuffer();
    int FindStadiumBuffer();
    void CreateBackgroundBuffers();
    void CreateStadiumBuffers();
    void OpenArchive(const char* path, HANDLE_def** archive, int* bufferSize);
    static int GetArchiveBufferSize(const char* path);
    int FindFileByShape(cFEShape* shape);
    int FindFileByName(const char* name);
    int FindFileByType(int type);

    static cOnDemandManager* sManager;

    bool mCancelling;
    int mMode;
    HANDLE_def* mFaces;       // 0x08 the archives
    HANDLE_def* mStadiums;    // 0x0C
    HANDLE_def* mFields;      // 0x10
    HANDLE_def* mUniforms;    // 0x14
    HANDLE_def* mAwards;      // 0x18
    HANDLE_def* mLogos;       // 0x1C
    HANDLE_def* mBackgrounds; // 0x20
    HANDLE_def* mRewardPlayers;
    HANDLE_def* mRewardTeams;
    HANDLE_def* mRewardStadiums;
    HANDLE_def* mRewardUniforms; // 0x30
    HANDLE_def* mUpgrades;
    HANDLE_def* mSetupParts;
    HANDLE_def* mItems;
    HANDLE_def* mAttractions; // 0x40
    HANDLE_def* mVendors;
    HANDLE_def* mPromotions;
    HANDLE_def* mTickets;
    int mFaceSize; // 0x50 the memory that the largest picture of each archive needs
    int mStadiumSize;
    int mFieldSize;
    int mUniformSize;
    int mAwardSize; // 0x60
    int mLogoSize;
    int mBackgroundSize;
    int mRewardPlayerSize;
    int mRewardTeamSize; // 0x70
    int mRewardStadiumSize;
    int mRewardUniformSize;
    int mUpgradeSize;
    int mSetupPartSize; // 0x80
    int mItemSize;
    int mAttractionSize;
    int mVendorSize;
    int mPromotionSize; // 0x90
    int mTicketSize;
    char mUnk098;
    cOnDemandFile mFiles[10];     // 0x9C
    cLoadRequest mQueue[12];      // 0x2CD4
    int mQueueCount;              // 0x5D94
    bool mHasBackgroundBuffers;   // 0x5D98 two files keep memory for backgrounds
    bool mHasStadiumBuffers;      // 0x5D9C the same for stadiums
    bool mStadiumBuffersDeleted;  // 0x5DA0
    int mFileLimit;               // 0x5DA4
};

// Fades from one picture to another, for the background behind the menus and for the photos of a
// stadium by day and by night. The name is ours.
class cFEPictureFader {
public:
    static cFEPictureFader* Get();

    void Reset();
    // Runs once a frame.
    void Update();
    void Stop();
    // Shows a background. The one before it stays in the old shape and goes when the new one is up.
    void ShowBackground(cFEShape* shape, cFEShape* oldShape, const char* name, float fadeSpeed,
                        bool async);
    // Loads two pictures of a stadium, to fade between them.
    void ShowStadium(cFEShape* shape, const char* name, cFEShape* otherShape,
                     const char* otherName, float fadeSpeed, bool async);
    // Fades back to the other picture.
    void Reverse();
    void Destroy();
    void Clear();

private:
    cFEPictureFader();
    virtual ~cFEPictureFader();

    int GetState()
    {
        int state = cOnDemandManager::STATE_DONE;
        if (mFile != -1)
            state = cOnDemandManager::Get()->GetFileState(mFile);
        return state;
    }
    void ClearOther();

    static cFEPictureFader* sFader;

    cFEShape* mShape;
    char mName[12];       // 0x04
    int mFile;            // 0x10
    cFEShape* mOtherShape; // 0x14
    char mOtherName[12];  // 0x18
    int mOtherFile;       // 0x24
    bool mHasOther;       // 0x28
    bool mIsBackground;   // 0x2C
    bool mIsStadium;      // 0x30
    float mFadeSpeed;     // 0x34
    bool mFading;         // 0x38
    bool mFaded;          // 0x3C
};

// The names of the pictures of the ballparks, by the numbers of the ballparks' files (stadium.h).
extern const char* gStadiumPictureNames[];

// Set in the build for the disc of a magazine.
extern bool gOdmTest;

#endif
