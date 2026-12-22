#ifndef EAGL_SPHEREMAPMANAGER_H
#define EAGL_SPHEREMAPMANAGER_H

#include "eagl/base.h"
#include "eagl/geoprim.h"
#include "eagl/irradiance.h"
#include "realcore/realmath.h"

namespace EAGL {
class Device;
class DynamicLoader;
class DynamicModel;
class GeoPrimState;
class Model;
class RenderContext;
class TAR;
class TextureRenderContext;
class ViewPort;
} // namespace EAGL

namespace EAGLUtil {

// A sphere mesh uses separate position and normal arrays.
// In progress: only the arrays owned by SphereMapManager are identified here.
struct SphereMapGeoPrim : EAGL::GeoPrim {
    char mPad08[0x1C]; // Primitive input data before the vertex arrays.
    COORD3* mCoordinates;
    char mPad28[4]; // Input descriptor between position and normal pointers.
    COORD4* mNormals;
    char mPad30[8]; // Remaining primitive inputs.
};

// Maintains a grid of viewport images inside a texture for sphere mapping.
// In progress: the layout covers fields read or written by the recovered view and texture methods.
class SphereMapManager {
public:
    SphereMapManager(EAGL::Device* device, EAGL::RenderContext* renderContext);
    ~SphereMapManager();

    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* object, unsigned int size) {
        EAGLInternal::EAGLFree(object, size);
    }

    // Loads the model the pictures are drawn on and makes the texture that holds them.
    bool SetupSphereMaps();
    bool CreateSphereMap();
    void SetNumSphereMaps(int count);
    void SetSphereMapSize(int size);
    void GetUVScale(float& u, float& v) const;
    void GetUVOffset(int view, float& u, float& v) const;
    void SetViewMatrix(MATRIX4& matrix);
    EAGL::TAR* GetSphereMap();
    void SetIrradBlock(int view, EAGL::Irradiance* data);

private:
    EAGL::Device* mDevice;
    EAGL::TextureRenderContext* mTextureContext;
    EAGL::ViewPort** mViews;
    EAGL::TAR* mSphereMap;
    SphereMapGeoPrim* mMesh;
    int mMeshVertexCount;
    char mPad18[0xC]; // Mesh setup state not read by the recovered methods.
    EAGL::GeoPrimState* mMeshState;
    EAGL::DynamicModel* mDynamicModel;
    int mMeshSubdivision;
    EAGL::DynamicLoader* mLoader;
    EAGL::Model* mLoadedModel;
    int mViewCount;
    int mViewSize;
    const char* mModelFilename;
    void* mModelData;
    unsigned int mModelSize;
    int mColumns;
    int mRows;
    float mViewScale;
    EAGL::Irradiance* mIrradiance;
    EAGL::Irradiance** mViewData;
    int mMaxWidth;
    int mMaxHeight;
};

} // namespace EAGLUtil

#endif
