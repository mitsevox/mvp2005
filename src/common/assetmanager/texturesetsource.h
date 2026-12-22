// texturesetsource.h: TextureSetSource, which names one uniform's set of textures. The names are
// ours.
#ifndef TEXTURESETSOURCE_H
#define TEXTURESETSOURCE_H

// The two keys select a texture-set profile.
struct TextureSetSource {
    TextureSetSource() : mSourceKey(0), mVariantKey(0) {}
    TextureSetSource(int sourceKey, int variantKey) : mSourceKey(sourceKey), mVariantKey(variantKey) {}

    void SetVariantLetter(char letter);
    // The names of the files that go with the uniform. The menus, the field and the lettering each
    // have their own.
    void GetTeamName(char* name) const;
    void GetFileName(char* name) const;
    void GetName(char* name) const;
    void GetUniformFileName(char* name) const;
    void GetFontFileName(char* name) const;

    int mSourceKey;  // the club
    int mVariantKey; // which of its uniforms
};

#endif
