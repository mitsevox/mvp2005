#ifndef DATABASE_TUNING_STORAGE_H
#define DATABASE_TUNING_STORAGE_H

// The startup loader clears each table before reading its text file.
class DatabaseCsvStorage {
public:
    virtual void Clear() = 0;
    virtual void LoadFromText(const char* path) = 0;

private:
    int mLoaded;
};

// The native reset clears 14 row values.
class DatabaseFloatGrid14By5 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mRowValues[14];
    float mValues[14][5];
};

// The native reset clears five groups of eight 20-float rows.
class DatabaseFloatGrid5By8By20 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[5][8][20];
};

// The native reset clears 20 rows of three floats.
class DatabaseFloatGrid20By3 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][3];
};

// The native reset clears 20 rows of five floats.
class DatabaseFloatGrid20By5 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][5];
};

// The native reset clears 20 consecutive floats.
class DatabaseFloatSeries20 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20];
};

// The native reset clears 20 rows of two floats.
class DatabaseFloatGrid20By2 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[20][2];
};

// The native reset clears seven 48-byte groups.
class DatabaseFloatGrid7By3By2By2 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[7][3][2][2];
};

// The native reset clears 15 sixteen-byte records.
class DatabaseMixedRows15 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Row {
        unsigned int mWord0;
        float mValue;
        unsigned int mWord8;
        unsigned int mWordC;
    };

    Row mRows[15];
};

// The native reset clears 10 rows of four floats.
class DatabaseFloatGrid10By4 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[10][4];
};

// The native reset clears 19 twelve-byte records.
class DatabaseMixedRows19 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Row {
        float mValue;
        unsigned int mWord4;
        unsigned int mWord8;
    };

    Row mRows[19];
};

// The native reset clears three groups of fourteen eight-byte records.
class DatabaseMixedGrid3By14 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    struct Entry {
        float mWeight;
        unsigned int mWord4;
    };

    Entry mValues[3][14];
};

// The native reset clears 19 rows of 14 words.
class DatabaseWordGrid19By14 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    unsigned int mValues[19][14];
};

// The native reset clears 14 rows of 14 floats.
class DatabaseFloatGrid14By14 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[14][14];
};

// The native reset clears five rows of 16 floats.
class DatabaseFloatGrid5By16 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[5][16];
};

// The native reset clears 13 consecutive floats.
class DatabaseFloatSeries13 : public DatabaseCsvStorage {
public:
    virtual void Clear();
    virtual void LoadFromText(const char* path);

private:
    float mValues[13];
};

#endif
