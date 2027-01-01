// runnerinput.cpp: what the user's buttons and stick make the runners do.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runnerinput.cpp" (the __FILE__ SteerSlide
// passes when it empties the runner's command). Built inside runner_all.cpp (the runner folder is
// one unit). Its place there (the object's inner edges are open): after cRunAssignments, whose last
// function ends at 0x8026A10C, to StartUserRetreat at 0x8026A630. The path string lies among the
// constants of these functions, at 0x805DB704.
#line 1 "/mvp2004/source/common/ai/runner/runnerinput.cpp"
cRunnerEmptyPart::cRunnerEmptyPart() {
}

// Lets the user pick a runner and move the leads, unless the scene has taken control away. The
// leads can be moved only before the pitch and while it is on its way.
void cRunnerAIPrivate::UpdateUserControl(int phase, cRunnerCommands* commands) {
    if (mScene->IsPlayHeld())
        return;

    bool leads =
        phase == RUNPHASE_PREPITCH || phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR;
    SelectRunnerFromInset();
    SteerSelectedRunner(phase);
    if (leads)
        SteerLeads(mSelectedRunner);
    SteerSlide(phase, commands);
    SteerAllRunners(phase);
    if (phase != RUNPHASE_PREPITCH)
        AfterRunnerEventUpdate(commands);
}

// The post-event hook receives the frame's commands and has an empty implementation.
void cRunnerAIPrivate::AfterRunnerEventUpdate(cRunnerCommands*) {}

// The slide the user asks for by where they push the stick: straight in for up, 16 for down, and to
// one side or the other, with the hook when the push is down as well. At home the sides are the other
// way round.
inline int cRunnerAIPrivate::GetSlideForStick(float angle, float push) {
    const float narrow = 0.26179942f;
    const float wide = 1.5707965f;
    int slide = 11;
    if (!IsPadAngleWithinTolerance(angle, kPadAngleDown, narrow)) {
        if (IsPadAngleWithinTolerance(angle, kPadAngleUp, narrow)) {
            slide = 16;
        } else if (IsPadAngleWithinTolerance(angle, kPadAngleLeft, wide)) {
            slide = 12;
            if (IsPadAngleWithinTolerance(angle, kPadAngleUp, wide))
                slide = 14;
        } else if (IsPadAngleWithinTolerance(angle, kPadAngleRight, wide)) {
            slide = 13;
            if (IsPadAngleWithinTolerance(angle, kPadAngleUp, wide))
                slide = 15;
        }
    }
    if (mSelectedRunner && mSelectedRunner->mInt30 == 3) {
        if (slide == 13)
            slide = 12;
        else if (slide == 12)
            slide = 13;
        else if (slide == 14)
            slide = 15;
        else if (slide == 15)
            slide = 14;
    }
    return slide;
}

// Has the selected runner slide the way the user pushes the stick, once they are running. A runner
// already too close to the base for that slide keeps the arrival they had.
void cRunnerAIPrivate::SteerSlide(int phase, cRunnerCommands* commands) {
    if (mSelectedRunner) {
        bool leading = false;
        int stealing = mRunnerAI->HasStealStarted();
        if (phase == RUNPHASE_PREPITCH ||
            (!stealing && (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)))
            leading = true;
        int controller = mScene->GetControllerSlot(3);
        int base = mSelectedRunner->mInt30;
        if (base >= 0 && !leading) {
            float angle = ReadControllerAngle(controller, CONTROL_RUNNER_SLIDE);
            float push = ReadControllerValue(controller, CONTROL_RUNNER_SLIDE);
            if (push > 0.5f) {
                cRunnerCommand* command = commands->Get(mSelectedRunner->mSlot);
                cRunnerCommand* current = mCommands.Get(mSelectedRunner->mSlot);
                if (current->mState == RUNASSIGNMENT_FLYBALL &&
                    mBaseCache.mBase[mSelectedRunner->mSlot - 9] == -1)
                    return;
                if (command && current) {
                    int slide = GetSlideForStick(angle, push);
                    int next = mRunnerAI->GetAdvanceBase(mSelectedRunner);
                    if (phase == RUNPHASE_BALLINPLAY) {
                        cBallActor* ball = mScene->mBall;
                        if (mBaseCache.GetBase(mSelectedRunner->mSlot) == -1 &&
                            ball->mAction == 1 && ball->mFlightTime < 1.5f)
                            return;
                        mBaseCache.SetBase(mSelectedRunner->mSlot, next);
                    }
                    float distance = DistanceSquaredToBase(mSelectedRunner, base);
                    if (distance > sSlideDistances[slide]) {
                        command->Clear(mSelectedRunner, __FILE__, __LINE__);
                        command->mArrival = 5;
                        command->mUnk24 = slide;
                        if (slide != current->mUnk24 || current->mArrival != 5 ||
                            current->mBase != next)
                            mCommands.Clear(mSelectedRunner->mSlot);
                    } else if (current->mArrival == 2) {
                        int nearest = mSelectedRunner->GetNearestBase(0);
                        mBaseCache.SetBase(mSelectedRunner->mSlot, nearest);
                        command->mArrival = 3;
                    } else {
                        *command = *current;
                    }
                }
            }
        }
    }
}

// Brings a runner back to their base when the user asks for it between pitches. Returns whether they
// did.
bool cRunnerAIPrivate::StartUserRetreat(cRunnerCommand* command) {
    int advanceSelected;
    int retreatSelected;
    int advanceAll;
    int retreatAll;
    if (ReadLeadControls(&advanceSelected, &retreatSelected, &advanceAll, &retreatAll) &&
        (retreatAll || retreatSelected)) {
        cPlayer* runner = command->mRunner;
        StartLeadRetreat(runner, command, mRunAssignments.GetLeadSteps(runner), 1);
        return true;
    }
    return false;
}
