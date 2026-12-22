#ifndef UNK_TPEVENTCLASSES_H
#define UNK_TPEVENTCLASSES_H

#include "common/audio/tpevents.h"

// The sound events of AUDIO/AEMS/TPEVENTS.CSI as classes. To make one is to start the event; it
// keeps the event's parameters, each held to its range, and lets go of the event when it is
// deleted. The class names are EA's names for the events. The names inside them are ours.

// What all of them share: the memory comes from the sound engine, under its lock.
class cSoundEvent
{
public:
    static void* operator new(size_t size)
    {
        EA::Allocator::IAllocator* allocator;
        Csis::System::GetAllocator(&allocator);
        Csis::System::Lock();
        void* event = allocator->Alloc(size, NULLALLOCTVP);
        Csis::System::Unlock();
        return event;
    }

    static void operator delete(void* event)
    {
        EA::Allocator::IAllocator* allocator;
        Csis::System::GetAllocator(&allocator);
        Csis::System::Lock();
        allocator->Free(event, 0);
        Csis::System::Unlock();
    }

    int GetRefCount()
    {
        int count = 0;
        if (mpClass) {
            mpClass->GetRefCount(&count);
        }
        return count;
    }

protected:
    Csis::Class* mpClass;
};

class bat_hit : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 150) {
            speed = 150;
        }
        mData.mSpeed = speed;
    }

    bat_hit(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&bat_hitHandle, &mData, &mpClass);
    }

    ~bat_hit()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class bat_swing : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 200) {
            speed = 200;
        }
        mData.mSpeed = speed;
    }

    bat_swing(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&bat_swingHandle, &mData, &mpClass);
    }

    ~bat_swing()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class pitcher_throw : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 120) {
            speed = 120;
        }
        mData.mSpeed = speed;
    }

    pitcher_throw(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&pitcher_throwHandle, &mData, &mpClass);
    }

    ~pitcher_throw()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class reg_throw : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 120) {
            speed = 120;
        }
        mData.mSpeed = speed;
    }

    reg_throw(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&reg_throwHandle, &mData, &mpClass);
    }

    ~reg_throw()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class backcatcher_catch_pitch : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 120) {
            speed = 120;
        }
        mData.mSpeed = speed;
    }

    backcatcher_catch_pitch(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&backcatcher_catch_pitchHandle, &mData, &mpClass);
    }

    ~backcatcher_catch_pitch()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class collision : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    collision(int distance, int angle)
    {
        SetDistance(distance);
        SetAngle(angle);
        Csis::Class::CreateInstance(&collisionHandle, &mData, &mpClass);
    }

    ~collision()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
    };

    MemberData mData;
};

class reg_catch : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 10000) {
            distance = 10000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 120) {
            speed = 120;
        }
        mData.mSpeed = speed;
    }

    reg_catch(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&reg_catchHandle, &mData, &mpClass);
    }

    ~reg_catch()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class ball_hit_stadium_wall : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 200) {
            speed = 200;
        }
        mData.mSpeed = speed;
    }

    void SetParm4(int parm4)
    {
        if (parm4 < 0) {
            parm4 = 0;
        } else if (parm4 > 2) {
            parm4 = 2;
        }
        mData.mParm4 = parm4;
    }

    ball_hit_stadium_wall(int distance, int angle, int speed, int parm4)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        SetParm4(parm4);
        Csis::Class::CreateInstance(&ball_hit_stadium_wallHandle, &mData, &mpClass);
    }

    ~ball_hit_stadium_wall()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
        int mParm4;
    };

    MemberData mData;
};

class hit_by_pitch : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 150) {
            speed = 150;
        }
        mData.mSpeed = speed;
    }

    hit_by_pitch(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&hit_by_pitchHandle, &mData, &mpClass);
    }

    ~hit_by_pitch()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class helmet_hit : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 200) {
            speed = 200;
        }
        mData.mSpeed = speed;
    }

    helmet_hit(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&helmet_hitHandle, &mData, &mpClass);
    }

    ~helmet_hit()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class crowds : public cSoundEvent
{
public:
    crowds()
    {
        Csis::Class::CreateInstance(&crowdsHandle, &mData, &mpClass);
    }

    ~crowds()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class crowd_reset : public cSoundEvent
{
public:
    crowd_reset()
    {
        Csis::Class::CreateInstance(&crowd_resetHandle, &mData, &mpClass);
    }

    ~crowd_reset()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class game_start : public cSoundEvent
{
public:
    game_start()
    {
        Csis::Class::CreateInstance(&game_startHandle, &mData, &mpClass);
    }

    ~game_start()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class bat_bunt : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 120) {
            speed = 120;
        }
        mData.mSpeed = speed;
    }

    bat_bunt(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&bat_buntHandle, &mData, &mpClass);
    }

    ~bat_bunt()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class slide : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    slide(int distance, int angle)
    {
        SetDistance(distance);
        SetAngle(angle);
        Csis::Class::CreateInstance(&slideHandle, &mData, &mpClass);
    }

    ~slide()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
    };

    MemberData mData;
};

class ball_bounce : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 200) {
            speed = 200;
        }
        mData.mSpeed = speed;
    }

    ball_bounce(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&ball_bounceHandle, &mData, &mpClass);
    }

    ~ball_bounce()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class bat_drop : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 1000) {
            speed = 1000;
        }
        mData.mSpeed = speed;
    }

    bat_drop(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&bat_dropHandle, &mData, &mpClass);
    }

    ~bat_drop()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class applause : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    applause(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&applauseHandle, &mData, &mpClass);
    }

    ~applause()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class cheer : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    cheer(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&cheerHandle, &mData, &mpClass);
    }

    ~cheer()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class anticipation : public cSoundEvent
{
public:
    void SetFlightTicks(int flightTicks)
    {
        if (flightTicks < 0) {
            flightTicks = 0;
        } else if (flightTicks > 600) {
            flightTicks = 600;
        }
        mData.mFlightTicks = flightTicks;
    }

    anticipation(int flightTicks)
    {
        SetFlightTicks(flightTicks);
        Csis::Class::CreateInstance(&anticipationHandle, &mData, &mpClass);
    }

    ~anticipation()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mFlightTicks;
    };

    MemberData mData;
};

class boo : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    boo(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&booHandle, &mData, &mpClass);
    }

    ~boo()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class oh : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    oh(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&ohHandle, &mData, &mpClass);
    }

    ~oh()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class ohboos : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    ohboos(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&ohboosHandle, &mData, &mpClass);
    }

    ~ohboos()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class angry : public cSoundEvent
{
public:
    angry()
    {
        Csis::Class::CreateInstance(&angryHandle, &mData, &mpClass);
    }

    ~angry()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class cheerapls : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    cheerapls(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&cheeraplsHandle, &mData, &mpClass);
    }

    ~cheerapls()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class ohappls : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    ohappls(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&ohapplsHandle, &mData, &mpClass);
    }

    ~ohappls()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class ohcheers : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    ohcheers(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&ohcheersHandle, &mData, &mpClass);
    }

    ~ohcheers()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class cheerapplsSHORT : public cSoundEvent
{
public:
    cheerapplsSHORT()
    {
        Csis::Class::CreateInstance(&cheerapplsSHORTHandle, &mData, &mpClass);
    }

    ~cheerapplsSHORT()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class Umpire : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetCall(int call)
    {
        if (call < 0) {
            call = 0;
        } else if (call > 16) {
            call = 16;
        }
        mData.mCall = call;
    }

    Umpire(int distance, int angle, int call)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetCall(call);
        Csis::Class::CreateInstance(&UmpireHandle, &mData, &mpClass);
    }

    ~Umpire()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mCall;
    };

    MemberData mData;
};

class bat_break : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    bat_break(int distance, int angle)
    {
        SetDistance(distance);
        SetAngle(angle);
        Csis::Class::CreateInstance(&bat_breakHandle, &mData, &mpClass);
    }

    ~bat_break()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
    };

    MemberData mData;
};

class full_count : public cSoundEvent
{
public:
    void SetStrength(int strength)
    {
        if (strength < 0) {
            strength = 0;
        } else if (strength > 2) {
            strength = 2;
        }
        mData.mStrength = strength;
    }

    full_count(int strength)
    {
        SetStrength(strength);
        Csis::Class::CreateInstance(&full_countHandle, &mData, &mpClass);
    }

    ~full_count()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mStrength;
    };

    MemberData mData;
};

class speech : public cSoundEvent
{
public:
    speech()
    {
        Csis::Class::CreateInstance(&speechHandle, &mData, &mpClass);
    }

    ~speech()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class broadcast_music : public cSoundEvent
{
public:
    broadcast_music()
    {
        Csis::Class::CreateInstance(&broadcast_musicHandle, &mData, &mpClass);
    }

    ~broadcast_music()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class batter_dit : public cSoundEvent
{
public:
    void SetDitty(int ditty)
    {
        if (ditty < 0) {
            ditty = 0;
        } else if (ditty > 7) {
            ditty = 7;
        }
        mData.mDitty = ditty;
    }

    batter_dit(int ditty)
    {
        SetDitty(ditty);
        Csis::Class::CreateInstance(&batter_ditHandle, &mData, &mpClass);
    }

    ~batter_dit()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDitty;
    };

    MemberData mData;
};

class batter_ditty_kill : public cSoundEvent
{
public:
    batter_ditty_kill()
    {
        Csis::Class::CreateInstance(&batter_ditty_killHandle, &mData, &mpClass);
    }

    ~batter_ditty_kill()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class excited_stay : public cSoundEvent
{
public:
    excited_stay()
    {
        Csis::Class::CreateInstance(&excited_stayHandle, &mData, &mpClass);
    }

    ~excited_stay()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class angry_stay : public cSoundEvent
{
public:
    angry_stay()
    {
        Csis::Class::CreateInstance(&angry_stayHandle, &mData, &mpClass);
    }

    ~angry_stay()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class vendor_generic : public cSoundEvent
{
public:
    vendor_generic()
    {
        Csis::Class::CreateInstance(&vendor_genericHandle, &mData, &mpClass);
    }

    ~vendor_generic()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class vendor_specific : public cSoundEvent
{
public:
    void SetTeam(int team)
    {
        if (team < 0) {
            team = 0;
        } else if (team > 30) {
            team = 30;
        }
        mData.mTeam = team;
    }

    vendor_specific(int team)
    {
        SetTeam(team);
        Csis::Class::CreateInstance(&vendor_specificHandle, &mData, &mpClass);
    }

    ~vendor_specific()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mTeam;
    };

    MemberData mData;
};

class vendor_create_ballpark : public cSoundEvent
{
public:
    void SetItem(int item)
    {
        if (item < 100) {
            item = 100;
        } else if (item > 113) {
            item = 113;
        }
        mData.mItem = item;
    }

    vendor_create_ballpark(int item)
    {
        SetItem(item);
        Csis::Class::CreateInstance(&vendor_create_ballparkHandle, &mData, &mpClass);
    }

    ~vendor_create_ballpark()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mItem;
    };

    MemberData mData;
};

class home_batter_ball_pos : public cSoundEvent
{
public:
    home_batter_ball_pos()
    {
        Csis::Class::CreateInstance(&home_batter_ball_posHandle, &mData, &mpClass);
    }

    ~home_batter_ball_pos()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_pitcher_ball_neg : public cSoundEvent
{
public:
    home_pitcher_ball_neg()
    {
        Csis::Class::CreateInstance(&home_pitcher_ball_negHandle, &mData, &mpClass);
    }

    ~home_pitcher_ball_neg()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_batter_walk : public cSoundEvent
{
public:
    home_batter_walk()
    {
        Csis::Class::CreateInstance(&home_batter_walkHandle, &mData, &mpClass);
    }

    ~home_batter_walk()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_walk : public cSoundEvent
{
public:
    road_batter_walk()
    {
        Csis::Class::CreateInstance(&road_batter_walkHandle, &mData, &mpClass);
    }

    ~road_batter_walk()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_batter_looking_strikeout : public cSoundEvent
{
public:
    home_batter_looking_strikeout()
    {
        Csis::Class::CreateInstance(&home_batter_looking_strikeoutHandle, &mData, &mpClass);
    }

    ~home_batter_looking_strikeout()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_looking_strikeout : public cSoundEvent
{
public:
    void SetAudioId(int audioId)
    {
        if (audioId < 0) {
            audioId = 0;
        } else if (audioId > 4000) {
            audioId = 4000;
        }
        mData.mAudioId = audioId;
    }

    road_batter_looking_strikeout(int audioId)
    {
        SetAudioId(audioId);
        Csis::Class::CreateInstance(&road_batter_looking_strikeoutHandle, &mData, &mpClass);
    }

    ~road_batter_looking_strikeout()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mAudioId;
    };

    MemberData mData;
};

class home_reached_base_specific : public cSoundEvent
{
public:
    void SetTeam(int team)
    {
        if (team < 0) {
            team = 0;
        } else if (team > 30) {
            team = 30;
        }
        mData.mTeam = team;
    }

    home_reached_base_specific(int team)
    {
        SetTeam(team);
        Csis::Class::CreateInstance(&home_reached_base_specificHandle, &mData, &mpClass);
    }

    ~home_reached_base_specific()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mTeam;
    };

    MemberData mData;
};

class home_batter_looking_strike : public cSoundEvent
{
public:
    home_batter_looking_strike()
    {
        Csis::Class::CreateInstance(&home_batter_looking_strikeHandle, &mData, &mpClass);
    }

    ~home_batter_looking_strike()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_looking_strike : public cSoundEvent
{
public:
    road_batter_looking_strike()
    {
        Csis::Class::CreateInstance(&road_batter_looking_strikeHandle, &mData, &mpClass);
    }

    ~road_batter_looking_strike()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class end_of_game_neg_generic : public cSoundEvent
{
public:
    end_of_game_neg_generic()
    {
        Csis::Class::CreateInstance(&end_of_game_neg_genericHandle, &mData, &mpClass);
    }

    ~end_of_game_neg_generic()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class end_of_game_pos_generic : public cSoundEvent
{
public:
    end_of_game_pos_generic()
    {
        Csis::Class::CreateInstance(&end_of_game_pos_genericHandle, &mData, &mpClass);
    }

    ~end_of_game_pos_generic()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class fielding_error : public cSoundEvent
{
public:
    fielding_error()
    {
        Csis::Class::CreateInstance(&fielding_errorHandle, &mData, &mpClass);
    }

    ~fielding_error()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_spectacular_catch : public cSoundEvent
{
public:
    home_spectacular_catch()
    {
        Csis::Class::CreateInstance(&home_spectacular_catchHandle, &mData, &mpClass);
    }

    ~home_spectacular_catch()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_spectacular_throw : public cSoundEvent
{
public:
    home_spectacular_throw()
    {
        Csis::Class::CreateInstance(&home_spectacular_throwHandle, &mData, &mpClass);
    }

    ~home_spectacular_throw()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_batter_bean : public cSoundEvent
{
public:
    home_batter_bean()
    {
        Csis::Class::CreateInstance(&home_batter_beanHandle, &mData, &mpClass);
    }

    ~home_batter_bean()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_bean : public cSoundEvent
{
public:
    road_batter_bean()
    {
        Csis::Class::CreateInstance(&road_batter_beanHandle, &mData, &mpClass);
    }

    ~road_batter_bean()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_batter_general : public cSoundEvent
{
public:
    home_batter_general()
    {
        Csis::Class::CreateInstance(&home_batter_generalHandle, &mData, &mpClass);
    }

    ~home_batter_general()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_pitcher_general : public cSoundEvent
{
public:
    home_pitcher_general()
    {
        Csis::Class::CreateInstance(&home_pitcher_generalHandle, &mData, &mpClass);
    }

    ~home_pitcher_general()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_batter_specific : public cSoundEvent
{
public:
    void SetAudioId(int audioId)
    {
        if (audioId < 0) {
            audioId = 0;
        } else if (audioId > 4000) {
            audioId = 4000;
        }
        mData.mAudioId = audioId;
    }

    home_batter_specific(int audioId)
    {
        SetAudioId(audioId);
        Csis::Class::CreateInstance(&home_batter_specificHandle, &mData, &mpClass);
    }

    ~home_batter_specific()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mAudioId;
    };

    MemberData mData;
};

class home_homerun : public cSoundEvent
{
public:
    home_homerun()
    {
        Csis::Class::CreateInstance(&home_homerunHandle, &mData, &mpClass);
    }

    ~home_homerun()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_homerun : public cSoundEvent
{
public:
    road_homerun()
    {
        Csis::Class::CreateInstance(&road_homerunHandle, &mData, &mpClass);
    }

    ~road_homerun()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_team_jeering : public cSoundEvent
{
public:
    home_team_jeering()
    {
        Csis::Class::CreateInstance(&home_team_jeeringHandle, &mData, &mpClass);
    }

    ~home_team_jeering()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_reached_base_general : public cSoundEvent
{
public:
    home_reached_base_general()
    {
        Csis::Class::CreateInstance(&home_reached_base_generalHandle, &mData, &mpClass);
    }

    ~home_reached_base_general()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_batter_intentional_walk : public cSoundEvent
{
public:
    home_batter_intentional_walk()
    {
        Csis::Class::CreateInstance(&home_batter_intentional_walkHandle, &mData, &mpClass);
    }

    ~home_batter_intentional_walk()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_intentional_walk : public cSoundEvent
{
public:
    road_batter_intentional_walk()
    {
        Csis::Class::CreateInstance(&road_batter_intentional_walkHandle, &mData, &mpClass);
    }

    ~road_batter_intentional_walk()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_player_injured : public cSoundEvent
{
public:
    road_player_injured()
    {
        Csis::Class::CreateInstance(&road_player_injuredHandle, &mData, &mpClass);
    }

    ~road_player_injured()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_player_injured : public cSoundEvent
{
public:
    home_player_injured()
    {
        Csis::Class::CreateInstance(&home_player_injuredHandle, &mData, &mpClass);
    }

    ~home_player_injured()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_strikeout : public cSoundEvent
{
public:
    void SetAudioId(int audioId)
    {
        if (audioId < 0) {
            audioId = 0;
        } else if (audioId > 4000) {
            audioId = 4000;
        }
        mData.mAudioId = audioId;
    }

    road_batter_strikeout(int audioId)
    {
        SetAudioId(audioId);
        Csis::Class::CreateInstance(&road_batter_strikeoutHandle, &mData, &mpClass);
    }

    ~road_batter_strikeout()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mAudioId;
    };

    MemberData mData;
};

class road_player_taunting_specific : public cSoundEvent
{
public:
    void SetAudioId(int audioId)
    {
        if (audioId < 0) {
            audioId = 0;
        } else if (audioId > 4000) {
            audioId = 4000;
        }
        mData.mAudioId = audioId;
    }

    road_player_taunting_specific(int audioId)
    {
        SetAudioId(audioId);
        Csis::Class::CreateInstance(&road_player_taunting_specificHandle, &mData, &mpClass);
    }

    ~road_player_taunting_specific()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mAudioId;
    };

    MemberData mData;
};

class home_batter_nearly_bean : public cSoundEvent
{
public:
    home_batter_nearly_bean()
    {
        Csis::Class::CreateInstance(&home_batter_nearly_beanHandle, &mData, &mpClass);
    }

    ~home_batter_nearly_bean()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_nearly_bean : public cSoundEvent
{
public:
    road_batter_nearly_bean()
    {
        Csis::Class::CreateInstance(&road_batter_nearly_beanHandle, &mData, &mpClass);
    }

    ~road_batter_nearly_bean()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class poor_runner : public cSoundEvent
{
public:
    poor_runner()
    {
        Csis::Class::CreateInstance(&poor_runnerHandle, &mData, &mpClass);
    }

    ~poor_runner()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class poor_hitter : public cSoundEvent
{
public:
    poor_hitter()
    {
        Csis::Class::CreateInstance(&poor_hitterHandle, &mData, &mpClass);
    }

    ~poor_hitter()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class poor_fielding : public cSoundEvent
{
public:
    poor_fielding()
    {
        Csis::Class::CreateInstance(&poor_fieldingHandle, &mData, &mpClass);
    }

    ~poor_fielding()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class poor_pitcher : public cSoundEvent
{
public:
    poor_pitcher()
    {
        Csis::Class::CreateInstance(&poor_pitcherHandle, &mData, &mpClass);
    }

    ~poor_pitcher()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_pitcher_specific : public cSoundEvent
{
public:
    void SetAudioId(int audioId)
    {
        if (audioId < 0) {
            audioId = 0;
        } else if (audioId > 4000) {
            audioId = 4000;
        }
        mData.mAudioId = audioId;
    }

    home_pitcher_specific(int audioId)
    {
        SetAudioId(audioId);
        Csis::Class::CreateInstance(&home_pitcher_specificHandle, &mData, &mpClass);
    }

    ~home_pitcher_specific()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mAudioId;
    };

    MemberData mData;
};

class home_batter_intentional_ball : public cSoundEvent
{
public:
    home_batter_intentional_ball()
    {
        Csis::Class::CreateInstance(&home_batter_intentional_ballHandle, &mData, &mpClass);
    }

    ~home_batter_intentional_ball()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_batter_intentional_ball : public cSoundEvent
{
public:
    road_batter_intentional_ball()
    {
        Csis::Class::CreateInstance(&road_batter_intentional_ballHandle, &mData, &mpClass);
    }

    ~road_batter_intentional_ball()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class intentional_ball_generic : public cSoundEvent
{
public:
    intentional_ball_generic()
    {
        Csis::Class::CreateInstance(&intentional_ball_genericHandle, &mData, &mpClass);
    }

    ~intentional_ball_generic()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_run_scored : public cSoundEvent
{
public:
    home_run_scored()
    {
        Csis::Class::CreateInstance(&home_run_scoredHandle, &mData, &mpClass);
    }

    ~home_run_scored()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_run_scored : public cSoundEvent
{
public:
    road_run_scored()
    {
        Csis::Class::CreateInstance(&road_run_scoredHandle, &mData, &mpClass);
    }

    ~road_run_scored()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_player_general_out : public cSoundEvent
{
public:
    road_player_general_out()
    {
        Csis::Class::CreateInstance(&road_player_general_outHandle, &mData, &mpClass);
    }

    ~road_player_general_out()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_team_general_out : public cSoundEvent
{
public:
    road_team_general_out()
    {
        Csis::Class::CreateInstance(&road_team_general_outHandle, &mData, &mpClass);
    }

    ~road_team_general_out()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_attempt_steal : public cSoundEvent
{
public:
    home_attempt_steal()
    {
        Csis::Class::CreateInstance(&home_attempt_stealHandle, &mData, &mpClass);
    }

    ~home_attempt_steal()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_attempt_steal : public cSoundEvent
{
public:
    road_attempt_steal()
    {
        Csis::Class::CreateInstance(&road_attempt_stealHandle, &mData, &mpClass);
    }

    ~road_attempt_steal()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_batter_swinging_strike : public cSoundEvent
{
public:
    home_batter_swinging_strike()
    {
        Csis::Class::CreateInstance(&home_batter_swinging_strikeHandle, &mData, &mpClass);
    }

    ~home_batter_swinging_strike()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_subbed_relief : public cSoundEvent
{
public:
    home_subbed_relief()
    {
        Csis::Class::CreateInstance(&home_subbed_reliefHandle, &mData, &mpClass);
    }

    ~home_subbed_relief()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_subbed_starter_neg : public cSoundEvent
{
public:
    home_subbed_starter_neg()
    {
        Csis::Class::CreateInstance(&home_subbed_starter_negHandle, &mData, &mpClass);
    }

    ~home_subbed_starter_neg()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_subbed_starter : public cSoundEvent
{
public:
    home_subbed_starter()
    {
        Csis::Class::CreateInstance(&home_subbed_starterHandle, &mData, &mpClass);
    }

    ~home_subbed_starter()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_subbed_relief : public cSoundEvent
{
public:
    road_subbed_relief()
    {
        Csis::Class::CreateInstance(&road_subbed_reliefHandle, &mData, &mpClass);
    }

    ~road_subbed_relief()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_subbed_starter : public cSoundEvent
{
public:
    road_subbed_starter()
    {
        Csis::Class::CreateInstance(&road_subbed_starterHandle, &mData, &mpClass);
    }

    ~road_subbed_starter()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class throw_error : public cSoundEvent
{
public:
    throw_error()
    {
        Csis::Class::CreateInstance(&throw_errorHandle, &mData, &mpClass);
    }

    ~throw_error()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class home_plyr_ump_argue : public cSoundEvent
{
public:
    home_plyr_ump_argue()
    {
        Csis::Class::CreateInstance(&home_plyr_ump_argueHandle, &mData, &mpClass);
    }

    ~home_plyr_ump_argue()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class ump_bad_call_generic : public cSoundEvent
{
public:
    ump_bad_call_generic()
    {
        Csis::Class::CreateInstance(&ump_bad_call_genericHandle, &mData, &mpClass);
    }

    ~ump_bad_call_generic()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class pitch_ump_bad_call : public cSoundEvent
{
public:
    pitch_ump_bad_call()
    {
        Csis::Class::CreateInstance(&pitch_ump_bad_callHandle, &mData, &mpClass);
    }

    ~pitch_ump_bad_call()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class road_plyr_ump_argue : public cSoundEvent
{
public:
    road_plyr_ump_argue()
    {
        Csis::Class::CreateInstance(&road_plyr_ump_argueHandle, &mData, &mpClass);
    }

    ~road_plyr_ump_argue()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class wild_pitch_road : public cSoundEvent
{
public:
    wild_pitch_road()
    {
        Csis::Class::CreateInstance(&wild_pitch_roadHandle, &mData, &mpClass);
    }

    ~wild_pitch_road()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class wild_pitch_home : public cSoundEvent
{
public:
    wild_pitch_home()
    {
        Csis::Class::CreateInstance(&wild_pitch_homeHandle, &mData, &mpClass);
    }

    ~wild_pitch_home()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class mound_visit_home_neg : public cSoundEvent
{
public:
    mound_visit_home_neg()
    {
        Csis::Class::CreateInstance(&mound_visit_home_negHandle, &mData, &mpClass);
    }

    ~mound_visit_home_neg()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class mound_visit_home_pos : public cSoundEvent
{
public:
    mound_visit_home_pos()
    {
        Csis::Class::CreateInstance(&mound_visit_home_posHandle, &mData, &mpClass);
    }

    ~mound_visit_home_pos()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class mound_visit_home_neutral : public cSoundEvent
{
public:
    mound_visit_home_neutral()
    {
        Csis::Class::CreateInstance(&mound_visit_home_neutralHandle, &mData, &mpClass);
    }

    ~mound_visit_home_neutral()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class mound_visit_road_neg : public cSoundEvent
{
public:
    mound_visit_road_neg()
    {
        Csis::Class::CreateInstance(&mound_visit_road_negHandle, &mData, &mpClass);
    }

    ~mound_visit_road_neg()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class mound_visit_road_pos : public cSoundEvent
{
public:
    mound_visit_road_pos()
    {
        Csis::Class::CreateInstance(&mound_visit_road_posHandle, &mData, &mpClass);
    }

    ~mound_visit_road_pos()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class mound_visit_road_neutral : public cSoundEvent
{
public:
    mound_visit_road_neutral()
    {
        Csis::Class::CreateInstance(&mound_visit_road_neutralHandle, &mData, &mpClass);
    }

    ~mound_visit_road_neutral()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class check_swing_home_pos : public cSoundEvent
{
public:
    check_swing_home_pos()
    {
        Csis::Class::CreateInstance(&check_swing_home_posHandle, &mData, &mpClass);
    }

    ~check_swing_home_pos()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class check_swing_home_neg : public cSoundEvent
{
public:
    check_swing_home_neg()
    {
        Csis::Class::CreateInstance(&check_swing_home_negHandle, &mData, &mpClass);
    }

    ~check_swing_home_neg()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class check_swing_road_pos : public cSoundEvent
{
public:
    check_swing_road_pos()
    {
        Csis::Class::CreateInstance(&check_swing_road_posHandle, &mData, &mpClass);
    }

    ~check_swing_road_pos()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class check_swing_road_neg : public cSoundEvent
{
public:
    check_swing_road_neg()
    {
        Csis::Class::CreateInstance(&check_swing_road_negHandle, &mData, &mpClass);
    }

    ~check_swing_road_neg()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class ejection_home : public cSoundEvent
{
public:
    ejection_home()
    {
        Csis::Class::CreateInstance(&ejection_homeHandle, &mData, &mpClass);
    }

    ~ejection_home()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class ejection_road : public cSoundEvent
{
public:
    ejection_road()
    {
        Csis::Class::CreateInstance(&ejection_roadHandle, &mData, &mpClass);
    }

    ~ejection_road()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class warning_home : public cSoundEvent
{
public:
    warning_home()
    {
        Csis::Class::CreateInstance(&warning_homeHandle, &mData, &mpClass);
    }

    ~warning_home()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class warning_road : public cSoundEvent
{
public:
    warning_road()
    {
        Csis::Class::CreateInstance(&warning_roadHandle, &mData, &mpClass);
    }

    ~warning_road()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class pickoff_attempt_homebatting : public cSoundEvent
{
public:
    pickoff_attempt_homebatting()
    {
        Csis::Class::CreateInstance(&pickoff_attempt_homebattingHandle, &mData, &mpClass);
    }

    ~pickoff_attempt_homebatting()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class pickoff_attempt_roadbatting : public cSoundEvent
{
public:
    pickoff_attempt_roadbatting()
    {
        Csis::Class::CreateInstance(&pickoff_attempt_roadbattingHandle, &mData, &mpClass);
    }

    ~pickoff_attempt_roadbatting()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class doubleplay_homebatting : public cSoundEvent
{
public:
    doubleplay_homebatting()
    {
        Csis::Class::CreateInstance(&doubleplay_homebattingHandle, &mData, &mpClass);
    }

    ~doubleplay_homebatting()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class doubleplay_roadbatting : public cSoundEvent
{
public:
    doubleplay_roadbatting()
    {
        Csis::Class::CreateInstance(&doubleplay_roadbattingHandle, &mData, &mpClass);
    }

    ~doubleplay_roadbatting()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class wood_impact : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 1000) {
            speed = 1000;
        }
        mData.mSpeed = speed;
    }

    wood_impact(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&wood_impactHandle, &mData, &mpClass);
    }

    ~wood_impact()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class metal_impact : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 1000) {
            speed = 1000;
        }
        mData.mSpeed = speed;
    }

    metal_impact(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&metal_impactHandle, &mData, &mpClass);
    }

    ~metal_impact()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class reward_sfx : public cSoundEvent
{
public:
    void SetReward(int reward)
    {
        if (reward < 0) {
            reward = 0;
        } else if (reward > 4) {
            reward = 4;
        }
        mData.mReward = reward;
    }

    reward_sfx(int reward)
    {
        SetReward(reward);
        Csis::Class::CreateInstance(&reward_sfxHandle, &mData, &mpClass);
    }

    ~reward_sfx()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mReward;
    };

    MemberData mData;
};

class chainlinkfence_impact : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 1000) {
            speed = 1000;
        }
        mData.mSpeed = speed;
    }

    chainlinkfence_impact(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&chainlinkfence_impactHandle, &mData, &mpClass);
    }

    ~chainlinkfence_impact()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class trampoline_impact : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 1000) {
            speed = 1000;
        }
        mData.mSpeed = speed;
    }

    trampoline_impact(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&trampoline_impactHandle, &mData, &mpClass);
    }

    ~trampoline_impact()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class ball_hit_ground : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 500) {
            distance = 500;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 200) {
            speed = 200;
        }
        mData.mSpeed = speed;
    }

    ball_hit_ground(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&ball_hit_groundHandle, &mData, &mpClass);
    }

    ~ball_hit_ground()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class lawnmower1 : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 100) {
            speed = 100;
        }
        mData.mSpeed = speed;
    }

    lawnmower1(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&lawnmower1Handle, &mData, &mpClass);
    }

    ~lawnmower1()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class lawnmower2 : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 100) {
            speed = 100;
        }
        mData.mSpeed = speed;
    }

    lawnmower2(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&lawnmower2Handle, &mData, &mpClass);
    }

    ~lawnmower2()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class lawnmower3 : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 100) {
            speed = 100;
        }
        mData.mSpeed = speed;
    }

    lawnmower3(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&lawnmower3Handle, &mData, &mpClass);
    }

    ~lawnmower3()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class ambience : public cSoundEvent
{
public:
    ambience()
    {
        Csis::Class::CreateInstance(&ambienceHandle, &mData, &mpClass);
    }

    ~ambience()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class numbersup : public cSoundEvent
{
public:
    void SetParm1(int parm1)
    {
        if (parm1 < 0) {
            parm1 = 0;
        } else if (parm1 > 200) {
            parm1 = 200;
        }
        mData.mParm1 = parm1;
    }

    numbersup(int parm1)
    {
        SetParm1(parm1);
        Csis::Class::CreateInstance(&numbersupHandle, &mData, &mpClass);
    }

    ~numbersup()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mParm1;
    };

    MemberData mData;
};

class numbersdown : public cSoundEvent
{
public:
    void SetParm1(int parm1)
    {
        if (parm1 < 0) {
            parm1 = 0;
        } else if (parm1 > 200) {
            parm1 = 200;
        }
        mData.mParm1 = parm1;
    }

    numbersdown(int parm1)
    {
        SetParm1(parm1);
        Csis::Class::CreateInstance(&numbersdownHandle, &mData, &mpClass);
    }

    ~numbersdown()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mParm1;
    };

    MemberData mData;
};

class numbersred : public cSoundEvent
{
public:
    void SetParm1(int parm1)
    {
        if (parm1 < 0) {
            parm1 = 0;
        } else if (parm1 > 200) {
            parm1 = 200;
        }
        mData.mParm1 = parm1;
    }

    numbersred(int parm1)
    {
        SetParm1(parm1);
        Csis::Class::CreateInstance(&numbersredHandle, &mData, &mpClass);
    }

    ~numbersred()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mParm1;
    };

    MemberData mData;
};

class round_passed : public cSoundEvent
{
public:
    round_passed()
    {
        Csis::Class::CreateInstance(&round_passedHandle, &mData, &mpClass);
    }

    ~round_passed()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class round_failed : public cSoundEvent
{
public:
    round_failed()
    {
        Csis::Class::CreateInstance(&round_failedHandle, &mData, &mpClass);
    }

    ~round_failed()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class pitchcount : public cSoundEvent
{
public:
    pitchcount()
    {
        Csis::Class::CreateInstance(&pitchcountHandle, &mData, &mpClass);
    }

    ~pitchcount()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class zone : public cSoundEvent
{
public:
    zone()
    {
        Csis::Class::CreateInstance(&zoneHandle, &mData, &mpClass);
    }

    ~zone()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class foulball : public cSoundEvent
{
public:
    foulball()
    {
        Csis::Class::CreateInstance(&foulballHandle, &mData, &mpClass);
    }

    ~foulball()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class foul_pole : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 1000) {
            speed = 1000;
        }
        mData.mSpeed = speed;
    }

    foul_pole(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&foul_poleHandle, &mData, &mpClass);
    }

    ~foul_pole()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class foul_wall : public cSoundEvent
{
public:
    void SetDistance(int distance)
    {
        if (distance < 0) {
            distance = 0;
        } else if (distance > 1000) {
            distance = 1000;
        }
        mData.mDistance = distance;
    }

    void SetAngle(int angle)
    {
        if (angle < 0) {
            angle = 0;
        } else if (angle > 65535) {
            angle = 65535;
        }
        mData.mAngle = angle;
    }

    void SetSpeed(int speed)
    {
        if (speed < 0) {
            speed = 0;
        } else if (speed > 1000) {
            speed = 1000;
        }
        mData.mSpeed = speed;
    }

    foul_wall(int distance, int angle, int speed)
    {
        SetDistance(distance);
        SetAngle(angle);
        SetSpeed(speed);
        Csis::Class::CreateInstance(&foul_wallHandle, &mData, &mpClass);
    }

    ~foul_wall()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mDistance;
        int mAngle;
        int mSpeed;
    };

    MemberData mData;
};

class scorebarappear : public cSoundEvent
{
public:
    scorebarappear()
    {
        Csis::Class::CreateInstance(&scorebarappearHandle, &mData, &mpClass);
    }

    ~scorebarappear()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class scorebarup : public cSoundEvent
{
public:
    void SetFrom(int from)
    {
        if (from < 0) {
            from = 0;
        } else if (from > 100) {
            from = 100;
        }
        mData.mFrom = from;
    }

    void SetTo(int to)
    {
        if (to < 0) {
            to = 0;
        } else if (to > 100) {
            to = 100;
        }
        mData.mTo = to;
    }

    void SetRate(int rate)
    {
        if (rate < 0) {
            rate = 0;
        } else if (rate > 3000) {
            rate = 3000;
        }
        mData.mRate = rate;
    }

    scorebarup(int from, int to, int rate)
    {
        SetFrom(from);
        SetTo(to);
        SetRate(rate);
        Csis::Class::CreateInstance(&scorebarupHandle, &mData, &mpClass);
    }

    ~scorebarup()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mFrom;
        int mTo;
        int mRate;
    };

    MemberData mData;
};

class scorebardown : public cSoundEvent
{
public:
    void SetFrom(int from)
    {
        if (from < 0) {
            from = 0;
        } else if (from > 100) {
            from = 100;
        }
        mData.mFrom = from;
    }

    void SetTo(int to)
    {
        if (to < 0) {
            to = 0;
        } else if (to > 100) {
            to = 100;
        }
        mData.mTo = to;
    }

    void SetRate(int rate)
    {
        if (rate < 0) {
            rate = 0;
        } else if (rate > 3000) {
            rate = 3000;
        }
        mData.mRate = rate;
    }

    scorebardown(int from, int to, int rate)
    {
        SetFrom(from);
        SetTo(to);
        SetRate(rate);
        Csis::Class::CreateInstance(&scorebardownHandle, &mData, &mpClass);
    }

    ~scorebardown()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mFrom;
        int mTo;
        int mRate;
    };

    MemberData mData;
};

class grid_hit : public cSoundEvent
{
public:
    grid_hit()
    {
        Csis::Class::CreateInstance(&grid_hitHandle, &mData, &mpClass);
    }

    ~grid_hit()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class lowscoreIN : public cSoundEvent
{
public:
    void SetScore(int score)
    {
        if (score < 1) {
            score = 1;
        } else if (score > 2) {
            score = 2;
        }
        mData.mScore = score;
    }

    lowscoreIN(int score)
    {
        SetScore(score);
        Csis::Class::CreateInstance(&lowscoreINHandle, &mData, &mpClass);
    }

    ~lowscoreIN()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mScore;
    };

    MemberData mData;
};

class hiscore : public cSoundEvent
{
public:
    void SetScore(int score)
    {
        if (score < 1) {
            score = 1;
        } else if (score > 4) {
            score = 4;
        }
        mData.mScore = score;
    }

    hiscore(int score)
    {
        SetScore(score);
        Csis::Class::CreateInstance(&hiscoreHandle, &mData, &mpClass);
    }

    ~hiscore()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

    void CommitMemberData()
    {
        if (mpClass) {
            mpClass->SetMemberData(&mData);
        }
    }

private:
    struct MemberData
    {
        int mScore;
    };

    MemberData mData;
};

class blocks1_move : public cSoundEvent
{
public:
    blocks1_move()
    {
        Csis::Class::CreateInstance(&blocks1_moveHandle, &mData, &mpClass);
    }

    ~blocks1_move()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class blocks2_move : public cSoundEvent
{
public:
    blocks2_move()
    {
        Csis::Class::CreateInstance(&blocks2_moveHandle, &mData, &mpClass);
    }

    ~blocks2_move()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class wrong_pitch : public cSoundEvent
{
public:
    wrong_pitch()
    {
        Csis::Class::CreateInstance(&wrong_pitchHandle, &mData, &mpClass);
    }

    ~wrong_pitch()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class miss_grid : public cSoundEvent
{
public:
    miss_grid()
    {
        Csis::Class::CreateInstance(&miss_gridHandle, &mData, &mpClass);
    }

    ~miss_grid()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class timer : public cSoundEvent
{
public:
    timer()
    {
        Csis::Class::CreateInstance(&timerHandle, &mData, &mpClass);
    }

    ~timer()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class timerfive : public cSoundEvent
{
public:
    timerfive()
    {
        Csis::Class::CreateInstance(&timerfiveHandle, &mData, &mpClass);
    }

    ~timerfive()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class checkpoint : public cSoundEvent
{
public:
    checkpoint()
    {
        Csis::Class::CreateInstance(&checkpointHandle, &mData, &mpClass);
    }

    ~checkpoint()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class crowd_ambience_pitchmini : public cSoundEvent
{
public:
    crowd_ambience_pitchmini()
    {
        Csis::Class::CreateInstance(&crowd_ambience_pitchminiHandle, &mData, &mpClass);
    }

    ~crowd_ambience_pitchmini()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

class randompen : public cSoundEvent
{
public:
    randompen()
    {
        Csis::Class::CreateInstance(&randompenHandle, &mData, &mpClass);
    }

    ~randompen()
    {
        if (mpClass) {
            mpClass->Release();
        }
    }

private:
    struct MemberData
    {
    };

    MemberData mData;
};

#endif
