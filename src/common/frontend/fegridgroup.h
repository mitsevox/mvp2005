// fegridgroup.h: a table of cells ("GridGroup" in the element type table): the lists, menus and
// calendars of the menu screens. The class name is EA's type name with the front end's prefix; the
// rest is ours (evidence.tsv).
#ifndef FEGRIDGROUP_H
#define FEGRIDGROUP_H

#include "common/frontend/feelement.h"

// A table whose cells are the groups "X<column>Y<row>", one of them selected. It scrolls when there
// are more rows or columns than it shows. In progress: virtual functions named by their slot are
// not read yet.
class cFEGridGroup : public cFEGroup {
public:
    cFEGridGroup(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                 int height, int rowCount, int columnCount, int visibleRowCount,
                 int visibleColumnCount, int row, int column, bool unkBit1, bool unkBit0,
                 bool flag7, bool unkBit2, int unk84, int unkF4, bool flag8, bool flag9,
                 float alpha);

    virtual void Init();
    virtual void Update();
    virtual int Unk030();
    virtual void Blend(cFEElement* from, cFEElement* to, float amount);
    virtual void SetHighlighted(bool highlighted);
    virtual bool Unk0B0(int value);
    virtual void SetId(int id);

    virtual void Unk118(int value) { mUnk44 = value; }
    virtual void Unk120();
    virtual void Unk128();
    virtual void Unk130();
    virtual void Unk138();
    virtual void Unk140();
    virtual void Unk148();
    virtual void Unk150();
    virtual void Unk158();
    virtual void Unk160();
    virtual void Unk168();
    virtual void Unk170();
    virtual void Unk178();

    // The scroll bars that show which part of the table is in view.
    virtual void SetVScroll(cFEVScroll* scroll) { mVScroll = scroll; }
    virtual void SetHScroll(cFEHScroll* scroll) { mHScroll = scroll; }

    // The directions, pressed and let go: move the selected cell.
    virtual void OnUp();
    virtual void OnUpReleased();
    virtual void OnDown();
    virtual void OnDownReleased();
    virtual void OnRight();
    virtual void OnRightReleased();
    virtual void OnLeft();
    virtual void OnLeftReleased();

    virtual int GetColumnCount() { return mColumnCount; }
    virtual int GetRowCount() { return mRowCount; }
    virtual int GetRow() { return mRow; }
    virtual int GetColumn() { return mColumn; }
    virtual int GetCellRowCount() { return mCellRowCount; }
    virtual int GetCellColumnCount() { return mCellColumnCount; }
    virtual int GetVisibleRowCount() { return mVisibleRowCount; }
    virtual int GetVisibleColumnCount() { return mVisibleColumnCount; }
    virtual bool Unk210() { return mUnkBit2; }

    virtual void SetSelection(int row, int column);
    virtual void SetRow(int row) { SetSelection(row, mColumn); }
    virtual void SetColumn(int column) { SetSelection(mRow, column); }
    virtual cFEElement* GetSelectedCell();
    virtual void Unk238();
    virtual void Unk240();
    virtual cFEElement* GetCell(int row, int column);
    virtual cFEElement* Unk250(int row, int column);

    // The first row and column in view.
    virtual int GetFirstVisibleColumn() { return mFirstVisibleColumn; }
    virtual void SetFirstVisibleColumn(int column);
    virtual int GetFirstVisibleRow() { return mFirstVisibleRow; }
    virtual void SetFirstVisibleRow(int row);
    // How many rows and columns the whole table has; 0 for as many as there are cells.
    virtual void SetTableSize(int rowCount, int columnCount);
    virtual void Unk280();
    virtual void SetVisibleRowCount(int count) { mVisibleRowCount = count; }
    virtual void SetVisibleColumnCount(int count) { mVisibleColumnCount = count; }
    virtual int GetFirstRow() { return mFirstRow; }
    virtual int GetFirstColumn() { return mFirstColumn; }

    virtual const char* GetSelectedCellName() { return GetCellName(mRow, mColumn); }
    virtual void Unk2B0(int value, int value2, int value3);
    virtual void Unk2B8(int value, int value2, int value3);
    virtual void Unk2C0(bool value) { mUnkBit4 = value; }
    virtual bool Unk2C8() { return mUnkBit4; }

    // The state of one cell.
    virtual void Unk2D0(int row, int column, bool value);
    virtual void SetCellEnabled(int row, int column, bool enabled);
    virtual void SetCellVisible(int row, int column, bool visible);
    virtual bool IsCellEnabled(int row, int column);
    virtual bool IsCellVisible(int row, int column);
    virtual bool Unk2F8(int row, int column);
    virtual void SetCellAlpha(int row, int column, float alpha);
    virtual float GetCellAlpha(int row, int column);

    virtual void ScrollLeft();
    virtual void ScrollRight();
    virtual void Unk320(int row, bool value);
    virtual void Unk328(int row, bool value);
    virtual void Unk330(int row, bool value);
    virtual void Unk338();
    virtual void SetSoundEnabled(bool enabled) { mSoundEnabled = enabled; }
    virtual void Unk348(bool value) { mUnkBit5 = value; }
    virtual bool Unk350() { return mUnkBit5; }
    virtual void PlaySound(int sound);

    virtual bool Unk360(int row, int column, int firstRow, int lastRow, int firstColumn,
                        int lastColumn);
    virtual void Unk368();
    virtual void Unk370();
    // The name of the group that shows a cell, "X<column>Y<row>".
    virtual const char* GetCellName(int row, int column);
    virtual bool Unk380(int row, int column, int* cellRow, int* cellColumn);
    virtual void Unk388();
    virtual void Unk390();
    virtual void Unk398();
    virtual void Unk3A0();
    virtual void Unk3A8();
    virtual void Unk3B0(int value);
    virtual void Unk3B8(int value);
    virtual void Unk3C0() {}
    virtual void Unk3C8();
    virtual void Unk3D0();
    virtual bool Unk3D8(int row, int column);
    virtual void Unk3E0();
    virtual void Unk3E8(int value, int value2, int value3, int value4, int value5);

private:
    int mUnk44;
    int mCellRowCount; // The cells there are groups for.
    int mCellColumnCount;
    int mRowCount; // The whole table, in view or not.
    int mColumnCount;
    int mVisibleRowCount;
    int mVisibleColumnCount;
    int mFirstRow; // The first row and column that can be selected; headings come before them.
    int mFirstColumn;
    int mRow;
    int mColumn;
    int mFirstVisibleRow;
    int mFirstVisibleColumn;
    cFEVScroll* mVScroll;
    cFEHScroll* mHScroll;
    unsigned int mUnkBit0 : 1;
    unsigned int mUnkBit1 : 1;
    unsigned int mUnkBit2 : 1;
    unsigned int mUnkBit3 : 1;
    unsigned int mUnkBit4 : 1;
    unsigned int mUnkBit5 : 1;
    unsigned int mUnkBit6 : 1;
    unsigned int mUnkBit7 : 1;
    unsigned int mSoundEnabled : 1;
    unsigned int mUnkBits : 23;
    int mUnk84;
    char mPad88[0x68]; // Cell tables and the timers that repeat a held button, not read yet.
    float mUnkF0;
    int mUnkF4;
};

#endif
