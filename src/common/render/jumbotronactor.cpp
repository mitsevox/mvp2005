// jumbotronactor.cpp: the actor of the ballpark's big screen. See scenerender.h. Built inside
// render_all.cpp; the file name is ours.
#include "common/render/scenerender.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager.h"
#include "common/render/native_render_api.h"
#include "gc/exception/gameloop.h"

int gDrawJumbotron = 1; // on. No known code sets it.

// Has nothing of its own to set up.
cJumbotronActor::cJumbotronActor(cTPScene* scene) : cAnimActor(7, scene)
{
}

// Has nothing of its own to free.
cJumbotronActor::~cJumbotronActor()
{
}

// The big screen has nothing to do between the frames.
void cJumbotronActor::ClientSlot5()
{
}

// Draws the big screen, with a new picture. The showdowns have none.
void cJumbotronActor::Update()
{
    cActorModelPart* part = mModel.FindPart(STADIUM_PART_JUMBOTRON);
    if (!gIsShowdown) {
        cJumbotronPicture* picture = gAssetManager->GetJumbotronPicture();
        picture->mTime = GetScene()->GetTime();
        picture->Update();
        if (part && gDrawJumbotron) {
            gRenderManager->CaptureJumbotronPicture();
            part->Draw();
        }
    }
}

// Joins the actor's model.
cActorModelPart::cActorModelPart(cActorModel* model, int id)
{
    model->AddPart(this, 0);
    mId = id;
    mUnk00 = 0;
}
