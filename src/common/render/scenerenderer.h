// scenerenderer.h: the object that draws the scenes, layer by layer, and chooses how detailed the
// model of each player is. Its code is in scenerenderer.cpp. Every name here is ours
// (evidence.tsv).
#ifndef SCENERENDERER_H
#define SCENERENDERER_H

class cPlayer;
class cPresentationCamera;
class cPresentationView;
class cTPScene;

// Whether the reflections on shiny surfaces are drawn.
extern int gDrawReflections;
// The players far out in the field are not all moved every frame.
extern bool gFarPlayersTakeTurns;

class cSceneRenderer {
public:
    cSceneRenderer();
    virtual ~cSceneRenderer();

    // Draws a scene's main layer by itself.
    void DrawScene(cTPScene* scene);
    // Draws the whole picture. With prepareModels everything gets its model ready first.
    void Draw(int prepareModels);

private:
    // How many players all the layers can show together.
    enum { kMaxChoices = 200 };

    // How detailed a player is on one layer.
    struct LevelChoice {
        cPlayer* mPlayer;   // 0x00
        float mLookedTime;  // 0x04 copied from the player; nothing reads it
        int mLevel;         // 0x08 0 is the most detailed; kModelLevelCount is not drawn at all
        int mTrack;         // 0x0C the layer
        float mDistance;    // 0x10 of two players on a level, the nearer one keeps it
        int mHasShadow;     // 0x14
    };

    // A player on the least detailed level.
    struct FarPlayer {
        cPlayer* mPlayer;
        float mLookedTime;
        int mTrack;
    };

    static int CompareChoices(const void* left, const void* right);

    // Gives every player who is seen the model for each layer.
    void ChooseLevels();
    void ListPlayers(cTPScene* scene, int slot, LevelChoice* choices, int* count, bool* isBallHit);
    void LimitLevels(int* count, LevelChoice* choices, FarPlayer* farPlayers);

    // List the players that a layer shows. Each is for another kind of picture.
    void ListJumboPlayers(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                          int track);
    void ListShowdownPlayers(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                             int track);
    void ListPiPPlayers(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                        int track);
    void ListBullpenPlayers(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                            int track);
    void ListBenchPlayers(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                          int track);
    void ListPinchHitter(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                         int track);
    void ListPitchPlayers(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                          int track);
    void ListHitPlayers(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                        int track);
    void ListPlayersByDistance(int slot, LevelChoice* choices, int* count, cPresentationView* view,
                               int track, bool isPlay);

    static void UpdateCamera(cPresentationView* view, cPresentationCamera* camera, int track);
    void DrawLayer(float* unused, int slot, int track, bool isPiP);
    void SetDetail(bool cameraMen, bool softBatterShadow, bool cheapField, bool superCheapField,
                   bool seats, bool particles, bool moundShadow);
    void SetLayerDetail(cPresentationView* view, int track, bool isDuel, bool isPitcherShowdown,
                        bool isBattingView);
    void CheckFarPlayers(cTPScene* scene);
    void FillPiPLayers();
};

// Lines of the debug menu: how long the graphics chip works, the flashes in the crowd and how bright they are,
// the graph of the frame rate, and the umpires in a pitcher showdown.
extern bool gShowGPUTimer;
extern bool gDrawFlashes;
extern float gFlashIntensity;
extern bool gDrawFrameRateGraph;
extern bool gDrawPRSUmpires;
// How much of the ballpark is drawn: the seats, and the player's shadow on the mound.
extern bool gDrawSeats;
extern int gDrawMoundShadow;

#endif
