// A choice of animations that stands for one animation.
unsigned int gSubContainerTypeId = HashString("cSubContainer", 0);

// A subcontainer resolves its chooser list on first use.
cSubContainer::cSubContainer() : cAnimAsset(gSubContainerTypeId), mChooserList(0)
{
}

// Exposes the chooser-list name used when the subcontainer is first opened.
void cSubContainer::Register()
{
    AddHash("chooserlist", &mChooserListName);
}

// Finds the container's chooser on first use and passes the question on to it.
int cSubContainer::Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d)
{
    if (!mChooserList)
        mChooserList = (cChooser*)cTunablesList::Get()->FindValue(mChooserListName);
    int result = 0;
    cChoice picked;
    if (mode == kChooseUpdate)
        result = mChooserList->UpdateChoice(&picked, context);
    else if (mode == kChooseFirst)
        result = mChooserList->Choose(&picked, context, b, c);
    else if (mode == kChooseAgain)
        result = mChooserList->ChooseAgain(&picked, context);
    else
        result = mChooserList->ChooseForEvent(&picked, context, d);
    if (result)
        *choice = picked;
    return result;
}

// The registry creates subcontainer records on the main heap.
cTunables* cSubContainer::Create()
{
    return new (cMemHeap::sMain) cSubContainer;
}

// Copies the chooser too, so the copy does not look it up again.
void cSubContainer::CopyTo(cSubContainer* destination)
{
    *destination = *this;
}

// The container keeps nothing of the name it was found by.
void cSubContainer::OnLoaded(unsigned int nameHash)
{
}
