// Works out where an animation would bring the player, without playing it.

// Works out how long until a connection leaves an animation that has played a fraction of its
// frames, and how far into the next animation it goes. When the transition is not known it is
// the first one that the connection has for the animation's start, its events and its end.
void GetTransitionTimes(cAnimationConnection* connection, cTransition* transition, int known,
                        cAnimInfo* info, cAnimation* next, float frames, float fraction,
                        float* wait, float* start)
{
    float duration;
    float time;
    *start = 0.0f;
    float frame = fraction * frames;
    int found = 0;
    cAnimationEventList* events;
    int count;
    if (info) {
        events = &info->GetEvents();
        count = events->GetCount();
    } else {
        count = 0;
        events = 0;
    }
    if (!known) {
        *wait = (1.0f - fraction) * frames;
        transition = connection->GetTransition(gStartEvent);
        duration = frames;
        time = 0.0f;
        for (int i = 0; i <= count + 1 && !found; ++i) {
            if (transition) {
                if (time >= frame) {
                    *wait = time - frame;
                    found = 1;
                } else if (transition->GetBlendStart() > cTransition::kAtEvent &&
                           frame < time + duration) {
                    *wait = 0.0f;
                    found = 1;
                }
            }
            if (!found) {
                if (i < count) {
                    transition = connection->GetTransition(events->GetEventType(i));
                    time = events->GetEventTime(i);
                    if (time > frames)
                        transition = 0;
                    duration = events->GetEventDuration(i);
                } else if (i == count) {
                    transition = connection->GetTransition(gEndEvent);
                    time = frames - 2.0f;
                    duration = 0.0f;
                }
            }
        }
    } else if (transition) {
        found = 1;
        if (transition->GetBlendStart() > cTransition::kDuringEvent) {
            if (transition->GetFromEvent() == gStartEvent) {
                duration = frames;
                time = 0.0f;
            } else if (transition->GetFromEvent() == gEndEvent) {
                duration = 0.0f;
                time = frames - 2.0f;
            } else {
                int index = events->FindEventType(transition->GetFromEvent());
                duration = events->GetEventDuration(index);
                time = events->GetEventTime(index);
            }
        }
    }
    if (found) {
        float nextDuration;
        int mode = transition->GetBlendStart();
        if (transition->GetToEvent() != gStartEvent) {
            cAnimationEventList* nextEvents = &next->GetAnimInfo()->GetEvents();
            int index = nextEvents->FindEventType(transition->GetToEvent());
            *start = nextEvents->GetEventTime(index);
            if (mode > cTransition::kDuringEvent)
                nextDuration = nextEvents->GetEventDuration(index);
        } else if (mode > cTransition::kDuringEvent) {
            nextDuration = next->GetFrameCount();
        }
        if (mode > cTransition::kDuringEvent && frame >= time) {
            float part = (frame - time) / duration;
            if (mode == cTransition::kReverseProgress)
                part = 1.0f - part;
            *start += nextDuration * part;
        }
        if (transition->GetToOffset() != 0.0f)
            *start += transition->GetToOffset();
        if (*start != 0.0f)
            *start /= next->GetFrameCount();
    }
}

// How much of a part of the animation, from rangeStart to rangeEnd, a step covers makes the
// time that the step takes at another speed.
float GetRateFactor(float start, float step, float rangeStart, float rangeEnd, float rate)
{
    if (start < rangeEnd && start + step > rangeStart) {
        float end = Smaller(start + step, rangeEnd);
        float begin = Larger(start, rangeStart);
        float part = (end - begin) / step;
        part = 1.0f - part + part / rate;
        return part;
    }
    return 1.0f;
}

// Shares the offset and the turn out over their parts of the animation.
void GetFitStep(const cChoiceFit* fit, COORD3* offset, float* turn, float start, float step)
{
    float end = start + step;
    if (fit->mHasOffset && end > fit->mOffsetStart) {
        float part = 0.0f;
        if (start < fit->mOffsetEnd) {
            float last = Smaller(end, fit->mOffsetEnd);
            float first = Larger(start, fit->mOffsetStart);
            part = (last - first) / (fit->mOffsetEnd - fit->mOffsetStart);
        }
        *offset = Scale(fit->mOffset, part);
    }
    if (fit->mHasTurn && end > fit->mTurnStart) {
        float part = 0.0f;
        if (start < fit->mTurnEnd) {
            float last = Smaller(end, fit->mTurnEnd);
            float first = Larger(start, fit->mTurnStart);
            part = (last - first) / (fit->mTurnEnd - fit->mTurnStart);
        }
        *turn = part * fit->mTurn;
    }
}

// Moves a player on by a part of an animation, from one frame to another. *position, *heading and
// *placement start as the player's own and get what the hips do in that part. The first of the
// nodes is the hips; the others end up relative to it, in the world's directions and size.
void cAnimationNode::MoveAhead(cAnimation* animation, int* first, float from, float to, int count,
                               int* nodes, float* heading, COORD3* position, MATRIX4* placement,
                               COORD3* positions, float* angles)
{
    COORD3 start;
    float startAngle;
    MATRIX4 rotation;
    COORD3 offset = *positions;
    float turn = *angles;
    if (animation->GetAnimInfo()->IsMirrored()) {
        offset.x = -offset.x;
        offset.z = -offset.z;
    }
    if (*first) {
        animation->GetNodePosition(mContext, mContext->GetHipsNodeIndex(), from, &start,
                                   &startAngle, 2);
        *first = 0;
    } else {
        animation->GetNodePosition(mContext, mContext->GetHipsNodeIndex(), from, &start,
                                   &startAngle, 0);
    }
    float angle = startAngle;
    if (mContext->IsMirrored())
        angle = -angle;
    MATRIX4_multyrot(placement, -angle * (0.5f / 3.14159265f), &rotation);
    animation->GetNodePositions(mContext, count, nodes, to, positions, angles, 0);
    float scale = mContext->GetModelScaleFactor();
    for (int i = 1; i < count; ++i) {
        positions[i].x -= positions->x;
        positions[i].z -= positions->z;
        positions[i].x *= scale;
        positions[i].y *= scale;
        positions[i].z *= scale;
        if (mContext->IsMirrored())
            positions[i].x = -positions[i].x;
        MATRIX4_vect3mult3(&positions[i], &rotation, &positions[i]);
    }
    positions->x -= start.x;
    positions->z -= start.z;
    *angles -= startAngle;
    if (mContext->IsMirrored()) {
        *angles = -*angles;
        positions->x = -positions->x;
    }
    *angles += turn;
    positions->x += offset.x;
    positions->z += offset.z;
    MATRIX4_vect3mult3(positions, &rotation, positions);
    MATRIX4_multyrot(placement, *angles * (0.5f / 3.14159265f), placement);
    *heading += *angles;
    position->x += positions->x;
    position->y = positions->y;
    position->z += positions->z;
}

int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, int flags)
{
    return PlayAhead(state, animation, event, time, 0, 0, 0, 0, 0, flags);
}

int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, COORD3* position, COORD3* angles,
                              cAnimationEvent** foundEvent, int flags)
{
    return PlayAhead(state, animation, event, time, 0, 0, position, angles, foundEvent, flags);
}

// Follows the graph from the state's animation to the asked one, as the player would, and then
// plays on to the event.
int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, int count, int* nodes, COORD3* positions,
                              COORD3* angles, cAnimationEvent** foundEvent, int flags)
{
    cChoice* choice = 0;
    Slot next;
    Slot slot;
    int adjusts = (flags & kAdjust) != 0;
    int needsPlace = 0;
    if (positions || angles || (flags & kMoveState))
        needsPlace = 1;
    int first = (state->mFlags & (cAnimationState::kHasTime | cAnimationState::kHasChoice |
                                   cAnimationState::kHasKind)) == 0;
    int timeUp = 0;
    float elapsed = 0.0f;
    if (!(flags & kLimitTime))
        *time = 0.0f;
    int hips = mContext->GetHipsNodeIndex();
    if (needsPlace && !count) {
        count = 1;
        nodes = &hips;
    }
    COORD3 ownPosition;
    if (!positions)
        positions = &ownPosition;
    COORD3 ownAngles;
    if (!angles)
        angles = &ownAngles;
    positions[0] = gZeroCoord3;
    *angles = gZeroCoord3;
    int i;
    for (i = 1; i < count; ++i)
        positions[i] = gZeroCoord3;
    if ((state->mFlags & cAnimationState::kHasAll) != cAnimationState::kHasAll) {
        if (!(state->mFlags & cAnimationState::kHasTransform)) {
            state->mTransform = *mContext->GetChooserTransform();
            float facing = mContext->GetHeading();
            float sine = sinf(facing);
            float cosine = cosf(facing);
            state->mTransform.m.m44[0][0] = cosine;
            state->mTransform.m.m44[0][1] = 0.0f;
            state->mTransform.m.m44[0][2] = -sine;
            state->mTransform.m.m44[1][0] = 0.0f;
            state->mTransform.m.m44[1][1] = 1.0f;
            state->mTransform.m.m44[1][2] = 0.0f;
            state->mTransform.m.m44[2][0] = sine;
            state->mTransform.m.m44[2][1] = 0.0f;
            state->mTransform.m.m44[2][2] = cosine;
        }
        if (!(state->mFlags & cAnimationState::kHasTime))
            state->mTime = mSlots[mSlot].mTime;
        if (!(state->mFlags & cAnimationState::kHasKind))
            state->mKindId = mKindId;
        if (!(state->mFlags & cAnimationState::kHasChoice)) {
            if (state->mFlags & cAnimationState::kHasKind) {
                LoadSlot(state->mKindId, &slot, mContext, 1, (int)state);
                choice = &slot.mChoice;
                state->mChoice = slot.mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = slot.mWarps[i];
            } else if (mSlots[mSlot].mChoice.mAssetCount) {
                choice = &mSlots[mSlot].mChoice;
                state->mChoice = mSlots[mSlot].mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = mSlots[mSlot].mWarps[i];
            } else if (mKindId) {
                LoadSlot(mKindId, &slot, mContext, 1, (int)state);
                choice = &slot.mChoice;
                state->mChoice = slot.mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = slot.mWarps[i];
            }
        } else if (!(state->mFlags & cAnimationState::kHasWarps)) {
            for (i = 0; i < Slot::kWarpCount; ++i)
                state->mWarps[i] = 0;
        }
    }
    if (state->mFlags & cAnimationState::kHasChoice)
        choice = &state->mChoice;
    if (event == gStartEvent && state->mKindId == animation)
        event = gLeaveCurrentEvent;
    next.mChoice.mAssetCount = 0;

    float unused = 0.0f; // Set in three places and never read.
    float start;
    float frames;
    MATRIX4 placement;
    MEM_clear(&placement, sizeof(placement));
    placement.m44[0][0] = placement.m44[1][1] = placement.m44[2][2] = placement.m44[3][3] = 1.0f;
    COORD3 position = gZeroCoord3;
    float heading = 0.0f;
    float seconds;
    float wait;
    float fraction = state->mTime;
    unsigned int kind = state->mKindId;
    cAnimation* current = 0;
    cAnimInfo* info = 0;
    int result = kReached;
    while (kind && kind != animation && (result & kReached) && !timeUp) {
        cTunables* connections[4];
        cAnimationConnection* connection;
        cTransition* transition;
        cState* from = cState::Find(kind);
        int connectionCount = from->FindConnections(animation, connections, 4);
        if (!choice->mAssetCount) {
            connection = 0;
        } else {
            current = choice->mAssets[0]->GetAsset()->GetAnimation();
            info = current->GetAnimInfo();
            frames = current->GetFrameCount() - 1.0f;
            wait = FindTransition(connections, connectionCount, info, current->GetAnimName(),
                                  fraction, fraction, &connection, &transition);
        }
        unsigned int nextKind;
        if (connection) {
            nextKind = connection->GetDestination(animation, mContext);
        } else {
            nextKind = animation;
            result = kReachedByCut;
            unused = 0.0f;
        }
        LoadSlot(nextKind, &next, mContext, 1, (int)state);
        if (!next.mChoice.mAssetCount) {
            result = kNothingToPlay;
            break;
        }
        for (i = 0; i < Slot::kWarpCount; ++i)
            state->mWarps[i] = next.mWarps[i];
        cAnimation* nextAnimation = next.mChoice.mAssets[0]->GetAsset()->GetAnimation();
        if (choice && !choice->mAssetCount) {
            result = kNothingToPlay;
            break;
        }
        if (connection) {
            int known = 1;
            cAnimationConnection* own =
                current->FindConnection((unsigned int)next.mChoice.mAssets[0]->GetAsset());
            if (own && own != connection) {
                transition = 0;
                known = 0;
            } else {
                own = connection;
            }
            GetTransitionTimes(own, transition, known, info, nextAnimation, frames, fraction,
                               &wait, &start);
        } else {
            if (from->mSnapDefault)
                wait = 0.0f;
            else if (FindStateConnection(from, kind))
                wait = 0.0f;
            else
                wait = (1.0f - fraction) * frames;
            start = 0.0f;
        }
        float frame = fraction * frames;
        if (wait > 0.0f && current) {
            seconds = wait / info->GetDataRate();
            if (adjusts) {
                for (i = 0; i < Slot::kWarpCount; ++i) {
                    if (state->mWarps[i])
                        state->mWarps[i]->SetTarget(mContext, (cChooseTarget*)state);
                }
                if (choice->mFit.mHasRate)
                    seconds *= GetRateFactor(fraction, wait / frames, choice->mFit.mRateStart,
                                             choice->mFit.mRateEnd, choice->mFit.mRate);
            }
            if ((flags & kLimitTime) && elapsed + seconds > *time) {
                float left = *time - elapsed;
                timeUp = 1;
                wait = left / seconds * wait;
                seconds = left;
            }
            if (needsPlace) {
                float to = floorf((frame + wait) * 10.0f + 0.5f) * 0.1f;
                if (to >= frames)
                    to = cAnimation::kEnd;
                *positions = gZeroCoord3;
                angles->y = 0.0f;
                if (adjusts)
                    GetFitStep(&choice->mFit, positions, &angles->y, fraction, wait / frames);
                MoveAhead(current, &first, frame, to, count ? count : 1, nodes, &heading,
                          &position, &placement, positions, &angles->y);
            }
        } else {
            seconds = 0.0f;
        }
        elapsed += seconds;
        if (timeUp) {
            fraction = (frame + wait) / frames;
        } else if (event == gLeaveCurrentEvent) {
            state->mTime += wait / frames;
            state->mFlags |= cAnimationState::kHasTime;
            break;
        } else {
            fraction = start;
            kind = nextKind;
        }
        state->mChoice = next.mChoice;
        choice = &state->mChoice;
        first = 0;
    }

    if (event != gLeaveCurrentEvent && !timeUp) {
        if (event == gStartEvent) {
            state->mFlags |= cAnimationState::kHasTime;
            state->mTime = 0.0f;
        } else {
            if (!kind) {
                unused = 0.0f;
                LoadSlot(animation, &next, mContext, 1, (int)state);
                result = kReachedByCut;
                state->mChoice = next.mChoice;
                choice = &state->mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = next.mWarps[i];
            }
            current = state->mChoice.mAssets[0]->GetAsset()->GetAnimation();
            info = current->GetAnimInfo();
            frames = current->GetFrameCount() - 1.0f;
            if (event != gEndEvent) {
                cAnimationEventList& events = info->GetEvents();
                int index = events.FindEventType(event);
                if (index >= 0) {
                    float frame = fraction * frames;
                    float to = events.GetEventTime(index);
                    if (flags & kEventEnd)
                        to += events.GetEventDuration(index);
                    float left = to - frame;
                    frame = floorf(frame * 10.0f + 0.5f) * 0.1f;
                    cAnimationEvent* found = events.GetEvent(index);
                    if (foundEvent)
                        *foundEvent = found;
                    cAnimationTransformEvent* transformEvent = found->GetTransformEvent();
                    if (left > 0.0f) {
                        float seconds = left / info->GetDataRate();
                        if (adjusts) {
                            for (i = 0; i < Slot::kWarpCount; ++i) {
                                if (state->mWarps[i])
                                    state->mWarps[i]->SetTarget(mContext, (cChooseTarget*)state);
                            }
                            if (choice->mFit.mHasRate)
                                seconds *= GetRateFactor(fraction, left / frames,
                                                         choice->mFit.mRateStart,
                                                         choice->mFit.mRateEnd,
                                                         choice->mFit.mRate);
                        }
                        if ((flags & kLimitTime) && elapsed + seconds > *time) {
                            float rest = *time - elapsed;
                            timeUp = 1;
                            left = rest / seconds * left;
                            seconds = rest;
                            to = frame + left;
                        }
                        if (needsPlace) {
                            for (i = 0; i < count; ++i) {
                                if (nodes[i] == mContext->GetTransformLimbNodeIndex())
                                    nodes[i] = transformEvent->GetTransformLimb();
                            }
                            *positions = gZeroCoord3;
                            angles->y = 0.0f;
                            if (adjusts)
                                GetFitStep(&choice->mFit, positions, &angles->y, fraction,
                                           left / frames);
                            MoveAhead(current, &first, frame, to, count, nodes, &heading,
                                      &position, &placement, positions, &angles->y);
                        }
                        elapsed += seconds;
                        state->mTime = to / frames;
                        state->mFlags |= cAnimationState::kHasTime;
                    } else if (flags & kElseEnd) {
                        event = gEndEvent;
                    } else {
                        result = kPassed;
                    }
                } else {
                    result = kNoEvent;
                }
            }
            if (event == gEndEvent) {
                float margin = 2.0f;
                if (info->GetPlayback()->mLoop)
                    margin = 0.0f;
                wait = (1.0f - fraction) * frames - margin;
                float seconds = wait / info->GetDataRate();
                if (adjusts) {
                    for (i = 0; i < Slot::kWarpCount; ++i) {
                        if (state->mWarps[i])
                            state->mWarps[i]->SetTarget(mContext, (cChooseTarget*)state);
                    }
                    if (choice->mFit.mHasRate)
                        seconds *= GetRateFactor(fraction, wait / frames, choice->mFit.mRateStart,
                                                 choice->mFit.mRateEnd, choice->mFit.mRate);
                }
                float to = cAnimation::kEnd;
                if ((flags & kLimitTime) && elapsed + seconds > *time) {
                    float rest = *time - elapsed;
                    timeUp = 1;
                    wait = rest / seconds * wait;
                    seconds = rest;
                    to = fraction * frames + wait;
                }
                elapsed += seconds;
                if (fraction < 1.0f && needsPlace) {
                    float frame = floorf(fraction * frames * 10.0f + 0.5f) * 0.1f;
                    *positions = gZeroCoord3;
                    angles->y = 0.0f;
                    if (adjusts)
                        GetFitStep(&choice->mFit, positions, &angles->y, fraction, wait / frames);
                    MoveAhead(current, &first, frame, to, count, nodes, &heading, &position,
                              &placement, positions, &angles->y);
                }
                state->mTime = 1.0f - 2.0f / frames;
                state->mFlags |= cAnimationState::kHasTime;
            }
        }
    }

    if (result & kReached) {
        if (needsPlace) {
            *positions = position;
            if ((flags & kOwnSpace) == 0) {
                for (i = 1; i < count; ++i) {
                    positions[i].x += position.x;
                    positions[i].z += position.z;
                    MATRIX4_vect3mult3(&positions[i], &state->mTransform.m, &positions[i]);
                }
                MATRIX4_vect3mult3(positions, &state->mTransform.m, positions);
            }
            angles->y = heading;
            // Asks for any other option, not for the lack of kOwnSpace as above: a caller that
            // wants its own space and more still gets the heading on the field.
            if (flags & ~kOwnSpace) {
                float facing =
                    -atan2f(state->mTransform.m.m44[0][2], state->mTransform.m.m44[0][0]);
                angles->y += facing;
            }
        }
        state->mFlags |= cAnimationState::kHasChoice | cAnimationState::kHasKind |
                         cAnimationState::kHasWarps;
        if (event == gLeaveCurrentEvent || timeUp)
            state->mKindId = kind;
        else
            state->mKindId = animation;
        if (flags & kMoveState) {
            MATRIX4_vect3mult3(&position, &state->mTransform.m, &position);
            state->mTransform.m.m44[3][0] = state->mTransform.m.m44[3][1] =
                state->mTransform.m.m44[3][2] = 0.0f;
            state->mTransform.m.m44[3][3] = 1.0f;
            MATRIX4_mult(&state->mTransform.m, &placement, &state->mTransform.m);
            state->mTransform.m.m44[3][0] = position.x;
            state->mTransform.m.m44[3][1] = 0.0f;
            state->mTransform.m.m44[3][2] = position.z;
            state->mTransform.m.m44[3][3] = 1.0f;
            state->mFlags |= cAnimationState::kHasTransform;
        } else {
            state->mFlags = 0;
        }
    }
    *time = elapsed;
    if (timeUp && result == kReached)
        result = kReachedTimeUp;
    return result;
}
