// databaselocale.h: the text the game shows, in the player's language.
#ifndef DATABASE_LOCALE_H
#define DATABASE_LOCALE_H

// Owns the loaded locale buffers for database text.
class DatabaseLocaleResources {
public:
    DatabaseLocaleResources();
    ~DatabaseLocaleResources();
    // Loads one of the text files into the first or the second buffer, unless that is in use.
    void LoadSource(int localeIndex, int primary);
    void ReleaseSources(int releasePrimary, int releaseSecondary);
    // The text with a number: a blank one when it has none, and 0 when no file is loaded.
    const unsigned short* GetText(int textId) const;
    // Whether the text is the one for the games. The menus have a file of their own.
    bool IsGameText() const { return mLocaleIndex != 0; }
    int GetLocaleIndex() const { return mLocaleIndex; }

private:
    int mLocaleIndex;
    void* mPrimarySource;
    void* mSecondarySource;
};

extern DatabaseLocaleResources* lbl_8061977C;

#endif
