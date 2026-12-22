// texturesetsource.h: TextureSetSource, which names one uniform's set of textures. The names are
// ours.
#ifndef TEXTURESETSOURCE_H
#define TEXTURESETSOURCE_H

// The two keys select a texture-set profile.
struct TextureSetSource {
    TextureSetSource() : mSourceKey(0), mVariantKey(0) {}
    TextureSetSource(int sourceKey, int variantKey) : mSourceKey(sourceKey), mVariantKey(variantKey) {}

    int mSourceKey;
    int mVariantKey;
};

#endif
