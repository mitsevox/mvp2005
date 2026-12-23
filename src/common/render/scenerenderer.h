// scenerenderer.h: the object that draws the scenes, layer by layer. Its code is in render_all.
// Every name here is ours (evidence.tsv). Declarations only.
#ifndef SCENERENDERER_H
#define SCENERENDERER_H

class cTPScene;

class cSceneRenderer {
public:
    cSceneRenderer();
    virtual ~cSceneRenderer();

    // Draws a scene's main layer by itself.
    void DrawScene(cTPScene* scene);
    // Draws the whole picture. With prepareModels everything gets its model ready first.
    void Draw(int prepareModels);
};

#endif
