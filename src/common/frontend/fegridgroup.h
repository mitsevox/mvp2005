// fegridgroup.h: a table of cells ("GridGroup" in the element type table): the lists, menus and
// calendars of the menu screens. The class name is EA's type name with the front end's prefix; the
// rest is ours (evidence.tsv).
#ifndef FEGRIDGROUP_H
#define FEGRIDGROUP_H

#include "common/frontend/feelement.h"
#include "common/frontend/ferepeat.h"
#include "common/frontend/fescroll.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"

template <class T>
class cPickList;

// What a column of a table holds, for sorting by it.
enum eFESortKind {
    FESORT_TEXT = 1,
    FESORT_WHOLE_NUMBER,
    FESORT_DECIMAL_NUMBER,
    FESORT_CONTRACT // years and money a year, such as "3 Y @ 500 / Y"
};

// A table whose cells are the groups "X<column>Y<row>", one of them selected. A table that is larger
// than what is in view either moves its cells, or keeps the texts of the whole table itself and
// shows the ones in view in the cells it has. The first rows and columns can be headings, which stay
// where they are. In progress: virtual functions named by their slot are not read yet.
class cFEGridGroup : public cFEGroup {
public:
    cFEGridGroup(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
                 int height, int rowCount, int columnCount, int visibleRowCount,
                 int visibleColumnCount, int row, int column, bool wrapsColumns, bool wrapsRows,
                 bool followsPointer, bool keepsTexts, cMemHeap* heap, cFEScreen* screen,
                 bool flag8, bool flag9, float alpha);
    virtual ~cFEGridGroup();

    virtual void Init();
    virtual void Update();
    // Uncovers the table row by row.
    virtual void Blend(cFEElement* from, cFEElement* to, float amount);
    virtual void SetHighlighted(bool highlighted);
    virtual bool CheckPointer(cFEScreen* screen);
    virtual void SetId(int id);

    // How many characters the table keeps for each cell.
    virtual void SetTextCapacity(int capacity) { mTextCapacity = capacity; }

    // Fill a column or a row from an array; last is -1 for all of it. type is the kind of element
    // that shows the cells.
    virtual void SetColumnValues(int column, const int* values, eFEElementType type, int first,
                                 int last);
    virtual void SetColumnTexts(int column, const unsigned short** texts, eFEElementType type,
                                int first, int last);
    virtual void SetColumnTexts(int column, const char** texts, eFEElementType type, int first,
                                int last);
    virtual void SetRowValues(int row, const int* values, eFEElementType type, int first,
                              int last);
    virtual void SetRowTexts(int row, const unsigned short** texts, eFEElementType type, int first,
                             int last);
    virtual void SetRowTexts(int row, const char** texts, eFEElementType type, int first,
                             int last);

    // What one cell shows. A value is an entry of a list, or a line of the language file for a text.
    virtual void SetCellValue(int row, int column, int value, eFEElementType type);
    virtual void SetCellText(int row, int column, const unsigned short* text, eFEElementType type);
    virtual void SetCellText(int row, int column, const char* text, eFEElementType type);
    virtual const unsigned short* GetCellText(int row, int column, eFEElementType type);
    // The same for the text with the given name.
    virtual void SetNamedText(int row, int column, const char* text, const char* name);
    virtual void SetNamedNumber(int row, int column, int number, const char* name);

    // The scroll bars that show which part of the table is in view.
    virtual void SetVScroll(cFEVScroll* scroll) { mVScroll = scroll; }
    virtual void SetHScroll(cFEHScroll* scroll) { mHScroll = scroll; }

    // The directions, pressed and let go: move the selected cell. They say whether the table used
    // the button.
    virtual bool OnUp();
    virtual bool OnUpReleased();
    virtual bool OnDown();
    virtual bool OnDownReleased();
    virtual bool OnRight();
    virtual bool OnRightReleased();
    virtual bool OnLeft();
    virtual bool OnLeftReleased();

    virtual int GetColumnCount() { return mColumnCount; }
    virtual int GetRowCount() { return mRowCount; }
    virtual int GetRow() { return mRow; }
    virtual int GetColumn() { return mColumn; }
    virtual int GetCellRowCount() { return mCellRowCount; }
    virtual int GetCellColumnCount() { return mCellColumnCount; }
    virtual int GetVisibleRowCount() { return mVisibleRowCount; }
    virtual int GetVisibleColumnCount() { return mVisibleColumnCount; }
    virtual bool KeepsTexts() { return mKeepsTexts; }

    virtual void SetSelection(int row, int column);
    virtual void SetRow(int row) { SetSelection(row, mColumn); }
    virtual void SetColumn(int column) { SetSelection(mRow, column); }
    virtual cFEGroup* GetSelectedCell();
    virtual void SelectPreviousRow();
    virtual void SelectNextRow();
    // The group that shows a cell of the table; 0 from both when the cell is not in view.
    virtual cFEGroup* GetCell(int row, int column);
    virtual cFEGroup* FindCell(int row, int column);

    // The first row and column in view.
    virtual int GetFirstVisibleColumn() { return mFirstVisibleColumn; }
    virtual void SetFirstVisibleColumn(int column)
    {
        mFirstVisibleColumn = column;
        if (mHScroll)
            mHScroll->SetIndex(column);
    }
    virtual int GetFirstVisibleRow() { return mFirstVisibleRow; }
    virtual void SetFirstVisibleRow(int row)
    {
        mFirstVisibleRow = row;
        if (mVScroll)
            mVScroll->SetIndex(row);
    }
    // How many rows and columns the whole table has. showRest leaves the cells past them on the
    // screen, but they cannot be selected.
    virtual void SetRowCount(int count, bool showRest);
    virtual void SetColumnCount(int count, bool showRest);
    virtual void SetVisibleRowCount(int count) { mVisibleRowCount = count; }
    virtual void SetVisibleColumnCount(int count) { mVisibleColumnCount = count; }
    virtual int GetFirstRow() { return mFirstRow; }
    virtual int GetFirstColumn() { return mFirstColumn; }

    virtual const char* GetSelectedCellName() { return GetCellName(mRow, mColumn); }
    // Sort the rows by a column. The array or the list has a value for each row, and is put in the
    // same order.
    virtual void SortRows(int column, bool descending, int* values);
    virtual void SortRows(int column, bool descending, cPickList<int>* list);
    // Whether the selection passes over cells that are not enabled.
    virtual void SetSkipsDisabled(bool skips) { mSkipsDisabled = skips; }
    virtual bool SkipsDisabled() { return mSkipsDisabled; }
    virtual int Unk030()
    {
        return (mOffsetsX ? MEM_getblocksize(mOffsetsX) : 0) +
               (mOffsetsY ? MEM_getblocksize(mOffsetsY) : 0) +
               (mTexts ? MEM_getblocksize(mTexts) : 0) + (mCells ? MEM_getblocksize(mCells) : 0) +
               (mFlags ? MEM_getblocksize(mFlags) : 0);
    }

    // The state of one cell.
    virtual void SetCellSelected(int row, int column, bool selected);
    virtual void SetCellEnabled(int row, int column, bool enabled);
    virtual void SetCellVisible(int row, int column, bool visible);
    virtual bool IsCellEnabled(int row, int column);
    virtual bool IsCellVisible(int row, int column);
    virtual bool IsCellSelected(int row, int column);
    virtual void SetCellAlpha(int row, int column, float alpha);
    virtual float GetCellAlpha(int row, int column);

    // Move what is in view by a column.
    virtual void ScrollLeft();
    virtual void ScrollRight();
    // The state of a whole row.
    virtual void SetRowSelected(int row, bool selected);
    virtual void SetRowEnabled(int row, bool enabled);
    virtual void SetRowVisible(int row, bool visible);
    // Reads the name of a cell back into its place in the table.
    virtual bool ParseCellName(const char* name, int* row, int* column);
    virtual void SetSoundEnabled(bool enabled) { mSoundEnabled = enabled; }
    // Whether the whole row of the selected cell is lit.
    virtual void SetHighlightsRow(bool highlights) { mHighlightsRow = highlights; }
    virtual bool HighlightsRow() { return mHighlightsRow; }
    virtual void PlaySound(int sound);

protected:
    // Whether a cell is in view: in the part that scrolls, in a heading above it, or in a heading
    // beside it.
    virtual bool IsInView(int row, int column, int firstRow, int lastRow, int firstColumn,
                          int lastColumn);
    virtual bool IsHeadingRowInView(int row, int column, int firstRow, int lastRow,
                                    int firstColumn, int lastColumn);
    virtual bool IsHeadingColumnInView(int row, int column, int firstRow, int lastRow,
                                       int firstColumn, int lastColumn);
    // The name of the group that shows a cell, "X<column>Y<row>".
    virtual const char* GetCellName(int row, int column);
    // The place among the groups of a cell of the table.
    virtual bool FindCellPlace(int row, int column, int* cellRow, int* cellColumn);
    // The name of the element that lights up with a column or row; -1 is the selected one.
    virtual const char* GetColumnHighlightName(int column);
    virtual const char* GetRowHighlightName(int row);
    virtual void ShowCell(int row, int column, int cellRow, int cellColumn);
    virtual void FreeTables();
    virtual void SwapRows(int row1, int row2, cPickList<int>* list, int* values, int* values2);
    // Move the selection to the next cell that can be selected.
    virtual void MoveRow(bool up);
    virtual void MoveColumn(bool left);
    virtual void Unk3C0();
    virtual int GetSortKind(int column);
    virtual void MeasureMeter();
    virtual bool CanSelect(int row, int column)
    {
        return !mSkipsDisabled || IsCellEnabled(row, column);
    }
    // The element that lights up while a row is uncovered.
    virtual cFEElement* FindRowFlash(int row);
    virtual void SortRowsWith(int column, bool descending, cPickList<int>* list, int* values,
                              int* values2);

private:
    bool HasInitial(const char* text); // 0x800CE23C
    // What the table keeps for a cell.
    unsigned short* GetKeptText(int row, int column)
    {
        return &mTexts[(row * mColumnCount + column) * mTextCapacity];
    }

    int mTextCapacity;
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
    unsigned int mWrapsRows : 1;
    unsigned int mWrapsColumns : 1;
    unsigned int mKeepsTexts : 1;
    unsigned int mPointed : 1; // The pointer picked the selected cell.
    unsigned int mSkipsDisabled : 1;
    unsigned int mHighlightsRow : 1;
    unsigned int mDragsVScroll : 1;
    unsigned int mDragsHScroll : 1;
    unsigned int mSoundEnabled : 1;
    unsigned int mUnkBits : 23;
    cMemHeap* mHeap;
    int* mOffsetsX; // Where the cells in view go, from the corner of the table.
    int* mOffsetsY;
    unsigned short* mTexts;
    cFEGroup** mCells;
    int* mFlags; // 1 selected, 2 enabled, 4 visible.
    float* mAlphas;
    cFERepeatTimer mUpRepeat;
    cFERepeatTimer mDownRepeat;
    cFERepeatTimer mLeftRepeat;
    cFERepeatTimer mRightRepeat;
    float mMeterWidth; // How wide the bar of a cell is when it is full.
    cFEScreen* mScreen;
};

#endif
