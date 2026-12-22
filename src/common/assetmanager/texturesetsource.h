// texturesetsource.h: TextureSetSource, which names one uniform's set of textures. The names are
// ours.
#ifndef TEXTURESETSOURCE_H
#define TEXTURESETSOURCE_H

// The clubs of the major leagues, in the order of the alphabet. The all-star teams are ALL_STARS_AWAY and
// ALL_STARS_HOME of feitemlist.h.
enum eTeamID {
    TEAMID_ANAHEIM,
    TEAMID_ARIZONA,
    TEAMID_ATLANTA,
    TEAMID_BALTIMORE,
    TEAMID_BOSTON,
    TEAMID_CHI_CUBS,
    TEAMID_CHI_WHITE_SOX,
    TEAMID_CINCINNATI,
    TEAMID_CLEVELAND,
    TEAMID_COLORADO,
    TEAMID_DETROIT,
    TEAMID_FLORIDA,
    TEAMID_HOUSTON,
    TEAMID_KANSAS_CITY,
    TEAMID_LOS_ANGELES,
    TEAMID_MILWAUKEE,
    TEAMID_MINNESOTA,
    TEAMID_NY_METS,
    TEAMID_NY_YANKEES,
    TEAMID_OAKLAND,
    TEAMID_PHILADELPHIA,
    TEAMID_PITTSBURGH,
    TEAMID_SAN_DIEGO,
    TEAMID_SAN_FRANCISCO,
    TEAMID_SEATTLE,
    TEAMID_ST_LOUIS,
    TEAMID_TAMPA_BAY,
    TEAMID_TEXAS,
    TEAMID_TORONTO,
    TEAMID_WASHINGTON
};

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
