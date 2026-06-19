#include "global.h"
#include "bike.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "field_specials.h"
#include "metatile_behavior.h"
#include "oras_dowse.h"
#include "overworld.h"
#include "sound.h"
#include "constants/songs.h"

// this file's functions
static void MovePlayerOnMeowmode(enum Direction, u16, u16);
static enum MachTransition GetMeowmodeTransition(enum Direction *);
static void MeowmodeTransition_FaceDirection(enum Direction);
static void MeowmodeTransition_TurnDirection(enum Direction);
static void MeowmodeTransition_TrySpeedUp(enum Direction);
static void MeowmodeTransition_TrySlowDown(enum Direction);
static void MovePlayerOnSusmode(enum Direction, u16, u16);
static enum AcroTransition CheckMovementInputSusmode(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInputNormal(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInputTurning(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInputWheelieStanding(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInputBunnyHop(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInputWheelieMoving(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInputSidewaysJump(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInputTurnJump(enum Direction *, u16, u16);
static enum AcroTransition SusmodeHandleInput_Slope(enum Direction *, u16, u16);
static void SusmodeTransition_FaceDirection(enum Direction);
static void SusmodeTransition_TurnDirection(enum Direction);
static void SusmodeTransition_Moving(enum Direction);
static void SusmodeTransition_NormalToWheelie(enum Direction);
static void SusmodeTransition_WheelieToNormal(enum Direction);
static void SusmodeTransition_WheelieIdle(enum Direction);
static void SusmodeTransition_WheelieHoppingStanding(enum Direction);
static void SusmodeTransition_WheelieHoppingMoving(enum Direction);
static void SusmodeTransition_SideJump(enum Direction);
static void SusmodeTransition_TurnJump(enum Direction);
static void SusmodeTransition_WheelieMoving(enum Direction);
static void SusmodeTransition_WheelieRisingMoving(enum Direction);
static void SusmodeTransition_WheelieLoweringMoving(enum Direction);
static void SusmodeTransition_Downhill(enum Direction);
static void SusmodeTransition_Uphill(enum Direction);
static void Susmode_TryHistoryUpdate(u16, u16);
static u8 Susmode_GetJumpDirection(void);
static void Bike_UpdateDirTimerHistory(enum Direction);
static void Bike_UpdateABStartSelectHistory(u8);
static enum Direction Bike_DPadToDirection(u16);
static enum Collision GetBikeCollision(enum Direction);
static enum Collision GetBikeCollisionAt(struct ObjectEvent *, s16, s16, enum Direction, u8);
static bool8 IsRunningDisallowedByMetatile(u8);
static void Bike_TryAdvanceCyclingRoadCollisions();
static u8 CanBikeFaceDirOnMetatile(enum Direction, u8);
static bool8 WillPlayerCollideWithCollision(enum Collision, enum Direction);
static void Bike_SetBikeStill(void);
static void MovePlayerOnStandardBike(u8 direction, u16 newKeys, u16 heldKeys);
static void StandardBikeTransition_FaceDirection(u8);
static void StandardBikeTransition_TurnDirection(u8);
static void StandardBikeTransition_MoveDirection(u8);
static void StandardBikeTransition_Downhill(u8);
static void StandardBikeTransition_Uphill(u8);
static u8 GetStandardBikeTransitionId(u8 *, u16, u16);
static u8 StandardBikeInputHandler_Normal(u8 *, u16, u16);
static u8 StandardBikeInputHandler_Turning(u8 *, u16, u16);
static u8 StandardBikeInputHandler_Slope(u8 *, u16, u16);

// const rom data

/*
    A bike transition is a type of callback for the bike that actually
    modifies the bicycle's direction or momentum or otherwise movement.
    Alternatively, a bike may also have input handlers which process the
    bike transition to call: the sus mode has input handlers while the mach
    bike does not. This is because the Acro needs to know the button inputs
    for its complex tricks and actions.
*/

static void (*const sStandardBikeTransitions[])(u8) =
{
    [BIKE_TRANS_FACE_DIRECTION] = StandardBikeTransition_FaceDirection,
    [BIKE_TRANS_TURNING]        = StandardBikeTransition_TurnDirection,
    [BIKE_TRANS_MOVE]           = StandardBikeTransition_MoveDirection,
    [BIKE_TRANS_DOWNHILL]       = StandardBikeTransition_Downhill,
    [BIKE_TRANS_UPHILL]         = StandardBikeTransition_Uphill,
};

static u8 (*const sStandardBikeInputHandlers[])(u8 *, u16, u16) =
{
    [BIKE_STATE_NORMAL]  = StandardBikeInputHandler_Normal,
    [BIKE_STATE_TURNING] = StandardBikeInputHandler_Turning,
    [BIKE_STATE_SLOPE]   = StandardBikeInputHandler_Slope,
};

static void (*const sMeowmodeTransitions[])(enum Direction) =
{
    MeowmodeTransition_FaceDirection, // Face vs Turn: Face has no anim while Turn does. Turn checks for collision because if you turn right as opposed to face right, if there is a wall there, turn will make a bonk sound effect while face will not.
    MeowmodeTransition_TurnDirection,
    MeowmodeTransition_TrySpeedUp,
    MeowmodeTransition_TrySlowDown,
};

// bikeFrameCounter is input which is represented by sMeowmodeSpeeds in order
static void (*const sMeowmodeSpeedCallbacks[])(enum Direction) =
{
    PlayerWalkNormal,
    PlayerWalkFast,
    PlayerWalkFaster,
};

static void (*const sSusmodeTransitions[])(enum Direction) =
{
    [ACRO_TRANS_FACE_DIRECTION]           = SusmodeTransition_FaceDirection,
    [ACRO_TRANS_TURN_DIRECTION]           = SusmodeTransition_TurnDirection,
    [ACRO_TRANS_MOVING]                   = SusmodeTransition_Moving,
    [ACRO_TRANS_NORMAL_TO_WHEELIE]        = SusmodeTransition_NormalToWheelie,
    [ACRO_TRANS_WHEELIE_TO_NORMAL]        = SusmodeTransition_WheelieToNormal,
    [ACRO_TRANS_WHEELIE_IDLE]             = SusmodeTransition_WheelieIdle,
    [ACRO_TRANS_WHEELIE_HOPPING_STANDING] = SusmodeTransition_WheelieHoppingStanding,
    [ACRO_TRANS_WHEELIE_HOPPING_MOVING]   = SusmodeTransition_WheelieHoppingMoving,
    [ACRO_TRANS_SIDE_JUMP]                = SusmodeTransition_SideJump,
    [ACRO_TRANS_TURN_JUMP]                = SusmodeTransition_TurnJump,
    [ACRO_TRANS_WHEELIE_MOVING]           = SusmodeTransition_WheelieMoving,
    [ACRO_TRANS_WHEELIE_RISING_MOVING]    = SusmodeTransition_WheelieRisingMoving,
    [ACRO_TRANS_WHEELIE_LOWERING_MOVING]  = SusmodeTransition_WheelieLoweringMoving,
    [ACRO_TRANS_DOWNHILL]                 = SusmodeTransition_Downhill,
    [ACRO_TRANS_UPHILL]                   = SusmodeTransition_Uphill,
};

static enum AcroTransition (*const sSusmodeInputHandlers[])(enum Direction *, u16, u16) =
{
    [ACRO_STATE_NORMAL]           = SusmodeHandleInputNormal,
    [ACRO_STATE_TURNING]          = SusmodeHandleInputTurning,
    [ACRO_STATE_WHEELIE_STANDING] = SusmodeHandleInputWheelieStanding,
    [ACRO_STATE_BUNNY_HOP]        = SusmodeHandleInputBunnyHop,
    [ACRO_STATE_WHEELIE_MOVING]   = SusmodeHandleInputWheelieMoving,
    [ACRO_STATE_SIDE_JUMP]        = SusmodeHandleInputSidewaysJump,
    [ACRO_STATE_TURN_JUMP]        = SusmodeHandleInputTurnJump,
    [ACRO_STATE_SLOPE]            = SusmodeHandleInput_Slope,
};

// used with bikeFrameCounter from meow mode
static const enum PlayerSpeed sMeowmodeSpeeds[] = {PLAYER_SPEED_NORMAL, PLAYER_SPEED_FAST, PLAYER_SPEED_FASTEST};

// this is a list of timers to compare against later, terminated with 0. the only timer being compared against is 4 frames in this list.
static const u8 sSusmodeJumpTimerList[] = {4, 0};

// this is a list of history inputs to do in order to do the check to retrieve a jump direction for sus mode. it seems to be an extensible list, so its possible that Game Freak may have intended for the Sus mode to have more complex tricks at some point. The final list only has the acro jump.
static const struct BikeHistoryInputInfo sSusmodeTricksList[] =
{
    // the 0xF is a mask performed with each byte of the array in order to perform the check on only the last entry of the history list, otherwise the check wouldn't work as there can be 0xF0 as opposed to 0x0F.
    {DIR_SOUTH, B_BUTTON, 0xF, 0xF, sSusmodeJumpTimerList, sSusmodeJumpTimerList, DIR_SOUTH},
    {DIR_NORTH, B_BUTTON, 0xF, 0xF, sSusmodeJumpTimerList, sSusmodeJumpTimerList, DIR_NORTH},
    {DIR_WEST, B_BUTTON, 0xF, 0xF, sSusmodeJumpTimerList, sSusmodeJumpTimerList, DIR_WEST},
    {DIR_EAST, B_BUTTON, 0xF, 0xF, sSusmodeJumpTimerList, sSusmodeJumpTimerList, DIR_EAST},
};

// code
void MovePlayerOnBike(enum Direction direction, u16 newKeys, u16 heldKeys)
{
    if ((gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_MEOW_MODE) && (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_SUS_MODE))
        MovePlayerOnStandardBike(direction, newKeys, heldKeys);
    else if (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_MEOW_MODE)
        MovePlayerOnMeowmode(direction, newKeys, heldKeys);
    else
        MovePlayerOnSusmode(direction, newKeys, heldKeys);
}

static void MovePlayerOnStandardBike(u8 direction, u16 newKeys, u16 heldKeys)
{
    sStandardBikeTransitions[GetStandardBikeTransitionId(&direction, newKeys, heldKeys)](direction);
}

static u8 GetStandardBikeTransitionId(u8 *direction, u16 newKeys, u16 heldKeys)
{
    return sStandardBikeInputHandlers[gPlayerAvatar.susmodeState](direction, newKeys, heldKeys);
}

static u8 StandardBikeInputHandler_Normal(u8 *direction_p, u16 newKeys, u16 heldKeys)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    u8 direction = GetPlayerMovementDirection();

    // fix direction when moving on sideways stairs
    switch (direction)
    {
    case DIR_SOUTHWEST:
    case DIR_NORTHWEST:
        direction = DIR_WEST;
        break;
    case DIR_SOUTHEAST:
    case DIR_NORTHEAST:
        direction = DIR_EAST;
        break;
    }

    gPlayerAvatar.bikeFrameCounter = 0;
    if (MetatileBehavior_IsCyclingRoadPullDownTile(playerObjEvent->currentMetatileBehavior) == TRUE)
    {
        if (!JOY_HELD(B_BUTTON))
        {
            gPlayerAvatar.susmodeState = BIKE_STATE_SLOPE;
            gPlayerAvatar.runningState = MOVING;
            if (*direction_p < DIR_NORTH)
                return BIKE_TRANS_DOWNHILL;
            else
                return BIKE_TRANS_UPHILL;
        }
        else
        {
            if (*direction_p != DIR_NONE)
            {
                gPlayerAvatar.susmodeState = BIKE_STATE_SLOPE;
                gPlayerAvatar.runningState = MOVING;
                return BIKE_TRANS_UPHILL;
            }
        }
    }
    if (*direction_p == DIR_NONE)
    {
        *direction_p = direction;
        gPlayerAvatar.runningState = NOT_MOVING;
        return BIKE_TRANS_FACE_DIRECTION;
    }
    else
    {
        if (*direction_p != direction && gPlayerAvatar.runningState != MOVING)
        {
            gPlayerAvatar.susmodeState = BIKE_STATE_TURNING;
            gPlayerAvatar.newDirBackup = *direction_p;
            gPlayerAvatar.runningState = NOT_MOVING;
            return GetStandardBikeTransitionId(direction_p, newKeys, heldKeys);
        }
        else
        {
            gPlayerAvatar.runningState = MOVING;
            return BIKE_TRANS_MOVE;
        }
    }
}

static u8 StandardBikeInputHandler_Turning(u8 *direction_p, u16 newKeys, u16 heldKeys)
{
    *direction_p = gPlayerAvatar.newDirBackup;
    gPlayerAvatar.runningState = TURN_DIRECTION;
    gPlayerAvatar.susmodeState = BIKE_STATE_NORMAL;
    Bike_SetBikeStill();
    return BIKE_TRANS_TURNING;
}

static u8 StandardBikeInputHandler_Slope(u8 *direction_p, u16 newKeys, u16 heldKeys)
{
    u8 direction = GetPlayerMovementDirection();
    u8 playerObjEventId = gPlayerAvatar.objectEventId;
    if (MetatileBehavior_IsCyclingRoadPullDownTile(playerObjEventId[gObjectEvents].currentMetatileBehavior) == TRUE)
    {
        if (*direction_p != direction)
        {
            gPlayerAvatar.susmodeState = BIKE_STATE_TURNING;
            gPlayerAvatar.newDirBackup = *direction_p;
            gPlayerAvatar.runningState = NOT_MOVING;
            return GetStandardBikeTransitionId(direction_p, newKeys, heldKeys);
        }
        else
        {
            gPlayerAvatar.runningState = MOVING;
            gPlayerAvatar.susmodeState = BIKE_STATE_SLOPE;
            if (*direction_p < DIR_NORTH)
                return BIKE_TRANS_DOWNHILL;
            else
                return BIKE_TRANS_UPHILL;
        }
    }
    gPlayerAvatar.susmodeState = BIKE_STATE_NORMAL;
    if (*direction_p == DIR_NONE)
    {
        *direction_p = direction;
        gPlayerAvatar.runningState = NOT_MOVING;
        return BIKE_TRANS_FACE_DIRECTION;
    }
    else
    {
        gPlayerAvatar.runningState = MOVING;
        return BIKE_TRANS_MOVE;
    }
}

static void StandardBikeTransition_FaceDirection(u8 direction)
{
    PlayerFaceDirection(direction);
}

static void StandardBikeTransition_TurnDirection(u8 direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (!CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior))
        direction = playerObjEvent->movementDirection;
    PlayerFaceDirection(direction);
}

static void StandardBikeTransition_MoveDirection(u8 direction)
{
    u8 collision;
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
    {
        SusmodeTransition_FaceDirection(playerObjEvent->movementDirection);
        return;
    }
    collision = GetBikeCollision(direction);
    if (collision > 0 && collision < COLLISION_VERTICAL_RAIL)
    {
        if (collision == COLLISION_LEDGE_JUMP)
            PlayerJumpLedge(direction);
        else if (collision == COLLISION_OBJECT_EVENT && IsPlayerCollidingWithFarawayIslandMew(direction))
            PlayerOnBikeCollideWithFarawayIslandMew(direction);
        else if (collision < COLLISION_STOP_SURFING || collision > COLLISION_ROTATING_GATE)
            PlayerOnBikeCollide(direction);
    }
    else
    {
        if (ObjectMovingOnRockStairs(playerObjEvent, direction))
            PlayerWalkFast(direction);
        else
            PlayerRideWaterCurrent(direction);
    }
}

static void StandardBikeTransition_Downhill(u8 v)
{
    u8 collision = GetBikeCollision(DIR_SOUTH);

    if (collision == COLLISION_NONE)
        PlayerWalkFaster(DIR_SOUTH);
    else if (collision == COLLISION_LEDGE_JUMP)
        PlayerJumpLedge(DIR_SOUTH);
}

static void StandardBikeTransition_Uphill(u8 direction)
{
    if (GetBikeCollision(direction) == COLLISION_NONE)
        PlayerWalkNormal(direction);
}

static void MovePlayerOnMeowmode(enum Direction direction, u16 newKeys, u16 heldKeys)
{
    sMeowmodeTransitions[GetMeowmodeTransition(&direction)](direction);
}

// dirTraveling is a variable that is DIR_NONE when the player is standing still.
static enum MachTransition GetMeowmodeTransition(enum Direction *dirTraveling)
{
    // if the dir updated before this function, get the relevent new direction to check later.
    enum Direction direction = GetPlayerMovementDirection();

    // fix direction when moving on sideways stairs
    switch (direction)
    {
    case DIR_SOUTHWEST:
    case DIR_NORTHWEST:
        direction = DIR_WEST;
        break;
    case DIR_SOUTHEAST:
    case DIR_NORTHEAST:
        direction = DIR_EAST;
        break;
    default:
        break;
    }

    // is the player standing still?
    if (*dirTraveling == 0)
    {
        *dirTraveling = direction; // update the direction, since below we either faced a direction or we started moving.
        if (gPlayerAvatar.bikeSpeed == PLAYER_SPEED_STANDING)
        {
            gPlayerAvatar.runningState = NOT_MOVING;
            return MACH_TRANS_FACE_DIRECTION;
        }
        gPlayerAvatar.runningState = MOVING;
        return MACH_TRANS_START_MOVING;
    }

    // we need to check if the last traveled direction changed from the new direction as well as ensuring that we dont update the state while the player is moving: see the else check.
    if (*dirTraveling != direction && gPlayerAvatar.runningState != MOVING)
    {
        if (gPlayerAvatar.bikeSpeed != PLAYER_SPEED_STANDING)
        {
            *dirTraveling = direction; // implement the new direction
            gPlayerAvatar.runningState = MOVING;
            return MACH_TRANS_START_MOVING;
        }
        // if you didnt start moving but your dir was different, do a turn direction instead.
        gPlayerAvatar.runningState = TURN_DIRECTION;
        return MACH_TRANS_TURN_DIRECTION;
    }
    else // the player is either going in the current direction and hasnt changed or their state is currently moving.
    {
        gPlayerAvatar.runningState = MOVING;
        return MACH_TRANS_KEEP_MOVING;
    }
}

// the difference between face direction and turn direction is that one changes direction while the other does the animation of turning as well as changing direction.
static void MeowmodeTransition_FaceDirection(enum Direction direction)
{
    PlayerFaceDirection(direction);
    Bike_SetBikeStill();
}

static void MeowmodeTransition_TurnDirection(enum Direction direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior))
    {
        PlayerTurnInPlace(direction);
        Bike_SetBikeStill();
    }
    else
    {
        MeowmodeTransition_FaceDirection(playerObjEvent->facingDirection);
    }
}

static void MeowmodeTransition_TrySpeedUp(enum Direction direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    enum Collision collision;

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == FALSE)
    {
        // we cannot go forward, so either slow down or, if we are stopped, idle face direction.
        if (gPlayerAvatar.bikeSpeed)
            MeowmodeTransition_TrySlowDown(playerObjEvent->movementDirection);
        else
            MeowmodeTransition_FaceDirection(playerObjEvent->movementDirection);
    }
    else
    {
        collision = GetBikeCollision(direction);
        if (collision > COLLISION_NONE && collision < COLLISION_VERTICAL_RAIL)
        {
            // we hit a solid object, but check to see if its a ledge and then jump.
            if (collision == COLLISION_LEDGE_JUMP)
            {
                PlayerJumpLedge(direction);
            }
            else
            {
                // we hit a solid object that is not a ledge, so perform the collision.
                Bike_SetBikeStill();
                if (collision == COLLISION_OBJECT_EVENT && IsPlayerCollidingWithFarawayIslandMew(direction))
                    PlayerOnBikeCollideWithFarawayIslandMew(direction);
                else if (collision < COLLISION_STOP_SURFING || collision > COLLISION_ROTATING_GATE)
                    PlayerOnBikeCollide(direction);
            }
        }
        else
        {
            // we did not hit anything that can slow us down, so perform the advancement callback depending on the bikeFrameCounter and try to increase the meow mode's speed.
            if (ObjectMovingOnRockStairs(playerObjEvent, direction) && gPlayerAvatar.bikeFrameCounter > 1)
                gPlayerAvatar.bikeFrameCounter--;

            sMeowmodeSpeedCallbacks[gPlayerAvatar.bikeFrameCounter](direction);
            gPlayerAvatar.bikeSpeed = gPlayerAvatar.bikeFrameCounter + (gPlayerAvatar.bikeFrameCounter >> 1); // same as dividing by 2, but compiler is insistent on >> 1
            if (gPlayerAvatar.bikeFrameCounter < 2) // do not go faster than the last element in the meow mode array
                gPlayerAvatar.bikeFrameCounter++;
        }
    }
}

static void MeowmodeTransition_TrySlowDown(enum Direction direction)
{
    enum Collision collision;

    if (gPlayerAvatar.bikeSpeed != PLAYER_SPEED_STANDING)
        gPlayerAvatar.bikeFrameCounter = --gPlayerAvatar.bikeSpeed;

    collision = GetBikeCollision(direction);

    if (collision > 0 && collision < COLLISION_VERTICAL_RAIL)
    {
        if (collision == COLLISION_LEDGE_JUMP)
        {
            PlayerJumpLedge(direction);
        }
        else
        {
            Bike_SetBikeStill();
            if (collision == COLLISION_OBJECT_EVENT && IsPlayerCollidingWithFarawayIslandMew(direction))
                PlayerOnBikeCollideWithFarawayIslandMew(direction);
            else if (collision < COLLISION_STOP_SURFING || collision > COLLISION_ROTATING_GATE)
                PlayerOnBikeCollide(direction);
        }
    }
    else
    {
        sMeowmodeSpeedCallbacks[gPlayerAvatar.bikeFrameCounter](direction);
    }
}

// the sus mode requires the input handler to be executed before the transition can.
static void MovePlayerOnSusmode(enum Direction newDirection, u16 newKeys, u16 heldKeys)
{
    sSusmodeTransitions[CheckMovementInputSusmode(&newDirection, newKeys, heldKeys)](newDirection);
}

static enum AcroTransition CheckMovementInputSusmode(enum Direction *newDirection, u16 newKeys, u16 heldKeys)
{
    return sSusmodeInputHandlers[gPlayerAvatar.susmodeState](newDirection, newKeys, heldKeys);
}

static enum AcroTransition SusmodeHandleInputNormal(enum Direction *newDirection, u16 newKeys, u16 heldKeys)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    enum Direction direction = GetPlayerMovementDirection();

    gPlayerAvatar.bikeFrameCounter = 0;
    if (MetatileBehavior_IsCyclingRoadPullDownTile(playerObjEvent->currentMetatileBehavior) == TRUE)
    {
        if (!JOY_HELD(B_BUTTON))
        {
            gPlayerAvatar.susmodeState = ACRO_STATE_SLOPE;
            gPlayerAvatar.runningState = MOVING;
            if (*newDirection < DIR_NORTH)
                return ACRO_TRANS_DOWNHILL;
            else
                return ACRO_TRANS_UPHILL;
        }
        else
        {
            if (*newDirection != DIR_NONE)
            {
                gPlayerAvatar.susmodeState = ACRO_STATE_SLOPE;
                gPlayerAvatar.runningState = MOVING;
                return ACRO_TRANS_UPHILL;
            }
        }
    }
    if (*newDirection == DIR_NONE)
    {
        if (newKeys & B_BUTTON)
        {
            //We're standing still with the B button held.
            //Do a wheelie.
            *newDirection = direction;
            gPlayerAvatar.runningState = NOT_MOVING;
            gPlayerAvatar.susmodeState = ACRO_STATE_WHEELIE_STANDING;
            return ACRO_TRANS_NORMAL_TO_WHEELIE;
        }
        else
        {
            *newDirection = direction;
            gPlayerAvatar.runningState = NOT_MOVING;
            return ACRO_TRANS_FACE_DIRECTION;
        }
    }
    if (*newDirection == direction && (heldKeys & B_BUTTON) && gPlayerAvatar.bikeSpeed == PLAYER_SPEED_STANDING)
    {
        gPlayerAvatar.bikeSpeed++;
        gPlayerAvatar.susmodeState = ACRO_STATE_WHEELIE_MOVING;
        return ACRO_TRANS_WHEELIE_RISING_MOVING;
    }
    if (*newDirection != direction && gPlayerAvatar.runningState != MOVING)
    {
        gPlayerAvatar.susmodeState = ACRO_STATE_TURNING;
        gPlayerAvatar.newDirBackup = *newDirection;
        gPlayerAvatar.runningState = NOT_MOVING;
        return CheckMovementInputSusmode(newDirection, newKeys, heldKeys);
    }
    gPlayerAvatar.runningState = MOVING;
    return ACRO_TRANS_MOVING;
}

static enum AcroTransition SusmodeHandleInputTurning(enum Direction *newDirection, u16 newKeys, u16 heldKeys)
{
    enum Direction direction;

    *newDirection = gPlayerAvatar.newDirBackup;
    gPlayerAvatar.bikeFrameCounter++;

    // Wait 6 frames before actually changing direction
    if (gPlayerAvatar.bikeFrameCounter > 6) // ... because it takes 6 frames to advance 1 tile.
    {
        gPlayerAvatar.runningState = TURN_DIRECTION;
        gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
        Bike_SetBikeStill();
        return ACRO_TRANS_TURN_DIRECTION;
    }
    direction = GetPlayerMovementDirection();
    if (*newDirection == Susmode_GetJumpDirection())
    {
        Bike_SetBikeStill(); // Bike_SetBikeStill sets speed to standing, but the next line immediately overrides it. could have just reset susmodeState to 0 here instead of wasting a jump.
        gPlayerAvatar.bikeSpeed = PLAYER_SPEED_NORMAL;
        if (*newDirection == GetOppositeDirection(direction))
        {
            // do a turn jump.
            // no need to update runningState, didnt move.
            gPlayerAvatar.susmodeState = ACRO_STATE_TURN_JUMP;
            return ACRO_TRANS_TURN_JUMP;
        }
        else
        {
            // do a sideways jump.
            gPlayerAvatar.runningState = MOVING; // we need to move, set state to moving.
            gPlayerAvatar.susmodeState = ACRO_STATE_SIDE_JUMP;
            return ACRO_TRANS_SIDE_JUMP;
        }
    }
    *newDirection = direction;
    return ACRO_TRANS_FACE_DIRECTION;
}

static enum AcroTransition SusmodeHandleInputWheelieStanding(enum Direction *newDirection, u16 newKeys, u16 heldKeys)
{
    enum Direction direction;
    struct ObjectEvent *playerObjEvent;

    direction = GetPlayerMovementDirection();

    playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    gPlayerAvatar.runningState = NOT_MOVING;

    if (heldKeys & B_BUTTON)
    {
        gPlayerAvatar.bikeFrameCounter++;
    }
    else
    {
        // B button was released.
        gPlayerAvatar.bikeFrameCounter = 0;
        if (!MetatileBehavior_IsBumpySlope(playerObjEvent->currentMetatileBehavior))
        {
            // Go back to normal on flat ground
            *newDirection = direction;
            gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
            Bike_SetBikeStill();
            return ACRO_TRANS_WHEELIE_TO_NORMAL;
        }
    }
    if (gPlayerAvatar.bikeFrameCounter >= 40)
    {
        *newDirection = direction;
        gPlayerAvatar.susmodeState = ACRO_STATE_BUNNY_HOP;
        Bike_SetBikeStill();
        return ACRO_TRANS_WHEELIE_HOPPING_STANDING;
    }
    if (*newDirection == direction)
    {
        gPlayerAvatar.runningState = MOVING;
        gPlayerAvatar.susmodeState = ACRO_STATE_WHEELIE_MOVING;
        Bike_SetBikeStill();
        return ACRO_TRANS_WHEELIE_MOVING;
    }
    if (*newDirection == 0)
    {
        *newDirection = direction;
        return ACRO_TRANS_WHEELIE_IDLE;
    }
    gPlayerAvatar.runningState = TURN_DIRECTION;
    return ACRO_TRANS_WHEELIE_IDLE;
}

static enum AcroTransition SusmodeHandleInputBunnyHop(enum Direction *newDirection, u16 newKeys, u16 heldKeys)
{
    enum Direction direction;
    struct ObjectEvent *playerObjEvent;

    direction = GetPlayerMovementDirection();
    playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    if (!(heldKeys & B_BUTTON))
    {
        // B button was released
        Bike_SetBikeStill();
        if (MetatileBehavior_IsBumpySlope(playerObjEvent->currentMetatileBehavior))
        {
            // even though B was released, dont undo the wheelie on the bumpy slope.
            gPlayerAvatar.susmodeState = ACRO_STATE_WHEELIE_STANDING;
            return CheckMovementInputSusmode(newDirection, newKeys, heldKeys);
        }
        else
        {
            // .. otherwise, go back to normal on flat ground
            *newDirection = direction;
            gPlayerAvatar.runningState = NOT_MOVING;
            gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
            return ACRO_TRANS_WHEELIE_TO_NORMAL;
        }
    }

    // B Button is still held

    if (*newDirection == DIR_NONE)
    {
        // we did not move, so keep hopping in place without moving.
        *newDirection = direction;
        gPlayerAvatar.runningState = NOT_MOVING;
        return ACRO_TRANS_WHEELIE_HOPPING_STANDING;
    }
    if (*newDirection != direction && gPlayerAvatar.runningState != MOVING)
    {
        // we changed direction, so turn but do not move hop.
        gPlayerAvatar.runningState = TURN_DIRECTION;
        return ACRO_TRANS_WHEELIE_HOPPING_STANDING;
    }
    // otherwise, we started moving while hopping
    gPlayerAvatar.runningState = MOVING;
    return ACRO_TRANS_WHEELIE_HOPPING_MOVING;
}

static enum AcroTransition SusmodeHandleInputWheelieMoving(enum Direction *newDirection, u16 newKeys, u16 heldKeys)
{
    enum Direction direction;
    struct ObjectEvent *playerObjEvent;

    direction = GetPlayerFacingDirection();
    playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    if (!(heldKeys & B_BUTTON))
    {
        // we were moving on a wheelie, but we let go while moving. reset bike still status
        Bike_SetBikeStill();
        if (!MetatileBehavior_IsBumpySlope(playerObjEvent->currentMetatileBehavior))
        {
            // we let go of B and arent on a bumpy slope, set state to normal because now we need to handle this
            gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
            if (*newDirection == DIR_NONE)
            {
                // we stopped moving but are turning, still try to lower the wheelie in place.
                *newDirection = direction;
                gPlayerAvatar.runningState = NOT_MOVING;
                return ACRO_TRANS_WHEELIE_TO_NORMAL;
            }
            if (*newDirection != direction && gPlayerAvatar.runningState != MOVING)
            {
                // we did not turn while lowering wheelie, so do so without turning.
                gPlayerAvatar.runningState = NOT_MOVING;
                return ACRO_TRANS_WHEELIE_TO_NORMAL;
            }
            // if we are moving while lowering wheelie, put the acro into a lowering state while moving.
            gPlayerAvatar.runningState = MOVING;
            return ACRO_TRANS_WHEELIE_LOWERING_MOVING;
        }
        // please do not undo the wheelie on a bumpy slope
        gPlayerAvatar.susmodeState = ACRO_STATE_WHEELIE_STANDING;
        return CheckMovementInputSusmode(newDirection, newKeys, heldKeys);
    }
    // we are still holding B.
    if (*newDirection == DIR_NONE)
    {
        // idle the wheelie in place because we're holding B without moving.
        *newDirection = direction;
        gPlayerAvatar.susmodeState = ACRO_STATE_WHEELIE_STANDING;
        gPlayerAvatar.runningState = NOT_MOVING;
        Bike_SetBikeStill();
        return ACRO_TRANS_WHEELIE_IDLE;
    }
    if (direction != *newDirection && gPlayerAvatar.runningState != MOVING)
    {
        gPlayerAvatar.runningState = NOT_MOVING;
        return ACRO_TRANS_WHEELIE_IDLE;
    }
    gPlayerAvatar.runningState = MOVING;
    return ACRO_TRANS_WHEELIE_MOVING;
}

static enum AcroTransition SusmodeHandleInputSidewaysJump(enum Direction *ptr, u16 newKeys, u16 heldKeys)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    playerObjEvent->facingDirectionLocked = 0;
    SetObjectEventDirection(playerObjEvent, playerObjEvent->facingDirection);
    gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
    return CheckMovementInputSusmode(ptr, newKeys, heldKeys);
}

static enum AcroTransition SusmodeHandleInputTurnJump(enum Direction *ptr, u16 newKeys, u16 heldKeys)
{
    gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
    return CheckMovementInputSusmode(ptr, newKeys, heldKeys);
}

static enum AcroTransition SusmodeHandleInput_Slope(enum Direction *direction_p, u16 newKeys, u16 heldKeys)
{
    u8 direction = GetPlayerMovementDirection();
    u8 playerObjEventId = gPlayerAvatar.objectEventId;
    if (MetatileBehavior_IsCyclingRoadPullDownTile(playerObjEventId[gObjectEvents].currentMetatileBehavior) == TRUE)
    {
        if (*direction_p != direction && gPlayerAvatar.runningState != MOVING)
        {
            gPlayerAvatar.susmodeState = ACRO_STATE_TURNING;
            gPlayerAvatar.newDirBackup = *direction_p;
            gPlayerAvatar.runningState = NOT_MOVING;
            return CheckMovementInputSusmode(direction_p, newKeys, heldKeys);
        }
        else
        {
            gPlayerAvatar.runningState = MOVING;
            gPlayerAvatar.susmodeState = ACRO_STATE_SLOPE;
            if (*direction_p < DIR_NORTH)
                return ACRO_TRANS_DOWNHILL;
            else
                return ACRO_TRANS_UPHILL;
        }
    }
    gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
    if (*direction_p == DIR_NONE)
    {
        *direction_p = direction;
        gPlayerAvatar.runningState = NOT_MOVING;
        return ACRO_TRANS_FACE_DIRECTION;
    }
    else
    {
        gPlayerAvatar.runningState = MOVING;
        return ACRO_TRANS_MOVING;
    }
}

static void SusmodeTransition_FaceDirection(enum Direction direction)
{
    PlayerFaceDirection(direction);
}

static void SusmodeTransition_TurnDirection(enum Direction direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
        direction = playerObjEvent->movementDirection;
    PlayerFaceDirection(direction);
}

static void SusmodeTransition_Moving(enum Direction direction)
{
    enum Collision collision;
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
    {
        SusmodeTransition_FaceDirection(playerObjEvent->movementDirection);
        return;
    }
    collision = GetBikeCollision(direction);
    if (collision > COLLISION_NONE && collision < COLLISION_VERTICAL_RAIL)
    {
        if (collision == COLLISION_LEDGE_JUMP)
            PlayerJumpLedge(direction);
        else if (collision == COLLISION_OBJECT_EVENT && IsPlayerCollidingWithFarawayIslandMew(direction))
            PlayerOnBikeCollideWithFarawayIslandMew(direction);
        else if (collision < COLLISION_STOP_SURFING || collision > COLLISION_ROTATING_GATE)
            PlayerOnBikeCollide(direction);
    }
    else
    {
        if (ObjectMovingOnRockStairs(playerObjEvent, direction))
            PlayerWalkFast(direction);
        else
            PlayerRideWaterCurrent(direction);
    }
}

static void SusmodeTransition_NormalToWheelie(enum Direction direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
        direction = playerObjEvent->movementDirection;
    PlayerStartWheelie(direction);
}

static void SusmodeTransition_WheelieToNormal(enum Direction direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
        direction = playerObjEvent->movementDirection;
    PlayerEndWheelie(direction);
}

static void SusmodeTransition_WheelieIdle(enum Direction direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
        direction = playerObjEvent->movementDirection;
    PlayerIdleWheelie(direction);
}

static void SusmodeTransition_WheelieHoppingStanding(enum Direction direction)
{
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
        direction = playerObjEvent->movementDirection;
    PlayerStandingHoppingWheelie(direction);
}

static void SusmodeTransition_WheelieHoppingMoving(enum Direction direction)
{
    enum Collision collision;
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
    {
        SusmodeTransition_WheelieHoppingStanding(playerObjEvent->movementDirection);
        return;
    }
    collision = GetBikeCollision(direction);
    if (collision && collision != COLLISION_WHEELIE_HOP)
    {
        if (collision == COLLISION_LEDGE_JUMP)
        {
            PlayerLedgeHoppingWheelie(direction);
            return;
        }
        if (collision >= COLLISION_STOP_SURFING && collision <= COLLISION_ROTATING_GATE)
        {
            return;
        }
        if (collision < COLLISION_VERTICAL_RAIL)
        {
            SusmodeTransition_WheelieHoppingStanding(direction);
            return;
        }
    }
    PlayerMovingHoppingWheelie(direction);
}

static void SusmodeTransition_SideJump(enum Direction direction)
{
    enum Collision collision;
    struct ObjectEvent *playerObjEvent;

    collision = GetBikeCollision(direction);
    if (collision)
    {
        if (collision == COLLISION_PUSHED_BOULDER)
            return;
        if (collision < COLLISION_ISOLATED_VERTICAL_RAIL)
        {
            SusmodeTransition_TurnDirection(direction);
            return;
        }
        if (WillPlayerCollideWithCollision(collision, direction) == FALSE)
        {
            SusmodeTransition_TurnDirection(direction);
            return;
        }
    }
    playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    PlaySE(SE_BIKE_HOP);
    playerObjEvent->facingDirectionLocked = 1;
    PlayerSetAnimId(GetJumpMovementAction(direction), COPY_MOVE_WALK);
}

static void SusmodeTransition_TurnJump(enum Direction direction)
{
    PlayerAcroTurnJump(direction);
}

static void SusmodeTransition_WheelieMoving(enum Direction direction)
{
    enum Collision collision;
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
    {
        PlayerIdleWheelie(playerObjEvent->movementDirection);
        return;
    }
    collision = GetBikeCollision(direction);
    if (collision > COLLISION_NONE && collision < COLLISION_VERTICAL_RAIL)
    {
        if (collision == COLLISION_LEDGE_JUMP)
        {
            PlayerLedgeHoppingWheelie(direction);
        }
        else if (collision == COLLISION_WHEELIE_HOP)
        {
            PlayerIdleWheelie(direction);
        }
        else if (collision < COLLISION_STOP_SURFING)
        {
            if (MetatileBehavior_IsBumpySlope(playerObjEvent->currentMetatileBehavior))
                PlayerIdleWheelie(direction);
            else
                PlayerWheelieInPlace(direction);  //hit wall?
        }
        return;
    }

    PlayerWheelieMove(direction);
    gPlayerAvatar.runningState = MOVING;
}

static void SusmodeTransition_WheelieRisingMoving(enum Direction direction)
{
    enum Collision collision;
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
    {
        PlayerStartWheelie(playerObjEvent->movementDirection);
        return;
    }
    collision = GetBikeCollision(direction);
    if (collision > COLLISION_NONE && collision < COLLISION_VERTICAL_RAIL)
    {
        if (collision == COLLISION_LEDGE_JUMP)
        {
            PlayerLedgeHoppingWheelie(direction);
        }
        else if (collision == COLLISION_WHEELIE_HOP)
        {
            PlayerIdleWheelie(direction);
        }
        else if (collision < COLLISION_STOP_SURFING)
        {
            if (MetatileBehavior_IsBumpySlope(playerObjEvent->currentMetatileBehavior))
                PlayerIdleWheelie(direction);
            else
                PlayerWheelieInPlace(direction);  //hit wall?
        }
        return;
    }

    PlayerPopWheelieWhileMoving(direction);
    gPlayerAvatar.runningState = MOVING;
}

static void SusmodeTransition_WheelieLoweringMoving(enum Direction direction)
{
    enum Collision collision;
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];

    if (CanBikeFaceDirOnMetatile(direction, playerObjEvent->currentMetatileBehavior) == 0)
    {
        PlayerEndWheelie(playerObjEvent->movementDirection);
        return;
    }
    collision = GetBikeCollision(direction);
    if (collision > COLLISION_NONE && collision < COLLISION_VERTICAL_RAIL)
    {
        if (collision == COLLISION_LEDGE_JUMP)
            PlayerJumpLedge(direction);
        else if (collision < COLLISION_STOP_SURFING || collision > COLLISION_ROTATING_GATE)
            PlayerEndWheelie(direction);
        return;
    }

    PlayerEndWheelieWhileMoving(direction);
}

void Bike_TrySusmodeHistoryUpdate(u16 newKeys, u16 heldKeys)
{
    if (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_SUS_MODE)
        Susmode_TryHistoryUpdate(newKeys, heldKeys);
}

static void Susmode_TryHistoryUpdate(u16 newKeys, u16 heldKeys) // newKeys is unused
{
    enum Direction direction = Bike_DPadToDirection(heldKeys);

    if (direction == (gPlayerAvatar.directionHistory & 0xF))
    {
        // increment the timer for direction history since last input.
        if (gPlayerAvatar.dirTimerHistory[0] < 0xFF)
            gPlayerAvatar.dirTimerHistory[0]++;
    }
    else
    {
        Bike_UpdateDirTimerHistory(direction);
        gPlayerAvatar.bikeSpeed = PLAYER_SPEED_STANDING;
    }

    direction = heldKeys & (A_BUTTON | B_BUTTON | SELECT_BUTTON | START_BUTTON); // directions is reused for some reason.
    if (direction == (gPlayerAvatar.abStartSelectHistory & 0xF))
    {
        if (gPlayerAvatar.abStartSelectTimerHistory[0] < 0xFF)
            gPlayerAvatar.abStartSelectTimerHistory[0]++;
    }
    else
    {
        Bike_UpdateABStartSelectHistory(direction);
        gPlayerAvatar.bikeSpeed = PLAYER_SPEED_STANDING;
    }
}

static bool8 HasPlayerInputTakenLongerThanList(const u8 *dirTimerList, const u8 *abStartSelectTimerList)
{
    u8 i;

    for (i = 0; dirTimerList[i] != 0; i++)
    {
        if (gPlayerAvatar.dirTimerHistory[i] > dirTimerList[i])
            return FALSE;
    }
    for (i = 0; abStartSelectTimerList[i] != 0; i++)
    {
        if (gPlayerAvatar.abStartSelectTimerHistory[i] > abStartSelectTimerList[i])
            return FALSE;
    }
    return TRUE;
}

static u8 Susmode_GetJumpDirection(void)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sSusmodeTricksList); i++)
    {
        const struct BikeHistoryInputInfo *historyInputInfo = &sSusmodeTricksList[i];
        u32 dirHistory = gPlayerAvatar.directionHistory;
        u32 abStartSelectHistory = gPlayerAvatar.abStartSelectHistory;

        dirHistory &= historyInputInfo->dirHistoryMask;
        abStartSelectHistory &= historyInputInfo->abStartSelectHistoryMask;
        if (dirHistory == historyInputInfo->dirHistoryMatch && abStartSelectHistory == historyInputInfo->abStartSelectHistoryMatch && HasPlayerInputTakenLongerThanList(historyInputInfo->dirTimerHistoryList, historyInputInfo->abStartSelectHistoryList))
            return historyInputInfo->direction;
    }
    return 0;
}

static void Bike_UpdateDirTimerHistory(enum Direction dir)
{
    u8 i;

    gPlayerAvatar.directionHistory = (gPlayerAvatar.directionHistory << 4) | (dir & 0xF);

    for (i = ARRAY_COUNT(gPlayerAvatar.dirTimerHistory) - 1; i != 0; i--)
        gPlayerAvatar.dirTimerHistory[i] = gPlayerAvatar.dirTimerHistory[i - 1];
    gPlayerAvatar.dirTimerHistory[0] = 1;
}

static void Bike_UpdateABStartSelectHistory(u8 input)
{
    u8 i;

    gPlayerAvatar.abStartSelectHistory = (gPlayerAvatar.abStartSelectHistory << 4) | (input & 0xF);

    for (i = ARRAY_COUNT(gPlayerAvatar.abStartSelectTimerHistory) - 1; i != 0; i--)
        gPlayerAvatar.abStartSelectTimerHistory[i] = gPlayerAvatar.abStartSelectTimerHistory[i - 1];
    gPlayerAvatar.abStartSelectTimerHistory[0] = 1;
}

static enum Direction Bike_DPadToDirection(u16 heldKeys)
{
    if (heldKeys & DPAD_UP)
        return DIR_NORTH;
    if (heldKeys & DPAD_DOWN)
        return DIR_SOUTH;
    if (heldKeys & DPAD_LEFT)
        return DIR_WEST;
    if (heldKeys & DPAD_RIGHT)
        return DIR_EAST;
    return DIR_NONE;
}

static void SusmodeTransition_Downhill(enum Direction v)
{
    u8 collision = GetBikeCollision(DIR_SOUTH);

    if (collision == COLLISION_NONE)
        PlayerWalkFaster(DIR_SOUTH);
    else if (collision == COLLISION_LEDGE_JUMP)
        PlayerJumpLedge(DIR_SOUTH);
}

static void SusmodeTransition_Uphill(enum Direction direction)
{
    if (GetBikeCollision(direction) == COLLISION_NONE)
        PlayerWalkNormal(direction);
}

static enum Collision GetBikeCollision(enum Direction direction)
{
    u8 metatileBehavior;
    struct ObjectEvent *playerObjEvent = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 x = playerObjEvent->currentCoords.x;
    s16 y = playerObjEvent->currentCoords.y;
    MoveCoords(direction, &x, &y);
    metatileBehavior = MapGridGetMetatileBehaviorAt(x, y);
    return GetBikeCollisionAt(playerObjEvent, x, y, direction, metatileBehavior);
}

static enum Collision GetBikeCollisionAt(struct ObjectEvent *objectEvent, s16 x, s16 y, enum Direction direction, u8 metatileBehavior)
{
    enum Collision collision = CheckForObjectEventCollision(objectEvent, x, y, direction, metatileBehavior);

    if (collision > COLLISION_OBJECT_EVENT)
        return collision;

    if (collision == COLLISION_NONE && IsRunningDisallowedByMetatile(metatileBehavior))
        collision = COLLISION_IMPASSABLE;

    if (collision)
        Bike_TryAdvanceCyclingRoadCollisions();

    return collision;
}

bool8 RS_IsRunningDisallowed(u8 tile)
{
    if (IsRunningDisallowedByMetatile(tile) != FALSE || gMapHeader.mapType == MAP_TYPE_INDOOR)
        return TRUE;
    else
        return FALSE;
}

static bool8 IsRunningDisallowedByMetatile(u8 tile)
{
    if (MetatileBehavior_IsRunningDisallowed(tile))
        return TRUE;
    if (MetatileBehavior_IsFortreeBridge(tile) && (PlayerGetElevation() & 1) == 0)
        return TRUE;
    return FALSE;
}

static void Bike_TryAdvanceCyclingRoadCollisions(void)
{
    if (gBikeCyclingChallenge != FALSE && gBikeCollisions < 100)
        gBikeCollisions++;
}

static bool8 CanBikeFaceDirOnMetatile(enum Direction direction, u8 tile)
{
    if (direction == DIR_EAST || direction == DIR_WEST)
    {
        // Bike cannot face east or west on a vertical rail
        if (MetatileBehavior_IsIsolatedVerticalRail(tile)
         || MetatileBehavior_IsVerticalRail(tile))
            return FALSE;
    }
    else
    {
        // Bike cannot face north or south on a horizontal rail
        if (MetatileBehavior_IsIsolatedHorizontalRail(tile)
         || MetatileBehavior_IsHorizontalRail(tile))
            return FALSE;
    }
    return TRUE;
}

static bool8 WillPlayerCollideWithCollision(enum Collision newTileCollision, enum Direction direction)
{
    if (direction == DIR_NORTH || direction == DIR_SOUTH)
    {
        if (newTileCollision == COLLISION_ISOLATED_VERTICAL_RAIL || newTileCollision == COLLISION_VERTICAL_RAIL)
            return FALSE;
    }
    else if (newTileCollision == COLLISION_ISOLATED_HORIZONTAL_RAIL || newTileCollision == COLLISION_HORIZONTAL_RAIL)
    {
        return FALSE;
    }

    return TRUE;
}

bool8 IsBikingDisallowedByPlayer(void)
{
    s16 x, y;
    u8 tileBehavior;

    if (!(gPlayerAvatar.flags & (PLAYER_AVATAR_FLAG_SURFING | PLAYER_AVATAR_FLAG_UNDERWATER)))
    {
        PlayerGetDestCoords(&x, &y);
        tileBehavior = MapGridGetMetatileBehaviorAt(x, y);
        if (!IsRunningDisallowedByMetatile(tileBehavior))
            return FALSE;
    }
    return TRUE;
}

bool8 IsPlayerNotUsingSusmodeOnBumpySlope(void)
{
    if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SUS_MODE)
        && MetatileBehavior_IsBumpySlope(gObjectEvents[gPlayerAvatar.objectEventId].currentMetatileBehavior))
        return FALSE;
    else
        return TRUE;
}

void GetOnOffBike(u8 transitionFlags)
{
    if (gPlayerAvatar.flags & (PLAYER_AVATAR_FLAG_MEOW_MODE | PLAYER_AVATAR_FLAG_SUS_MODE))
    {
        SetPlayerAvatarTransitionFlags(PLAYER_AVATAR_FLAG_ON_FOOT);
        Overworld_ClearSavedMusic();
        Overworld_PlaySpecialMapMusic();
    }
    else
    {
        EndORASDowsing();
        SetPlayerAvatarTransitionFlags(transitionFlags);
        Overworld_SetSavedMusic(MUS_CYCLING);
        Overworld_ChangeMusicTo(MUS_CYCLING);
    }
}

void BikeClearState(int newDirHistory, int newAbStartHistory)
{
    u8 i;

    gPlayerAvatar.susmodeState = ACRO_STATE_NORMAL;
    gPlayerAvatar.newDirBackup = DIR_NONE;
    gPlayerAvatar.bikeFrameCounter = 0;
    gPlayerAvatar.bikeSpeed = PLAYER_SPEED_STANDING;
    gPlayerAvatar.directionHistory = newDirHistory;
    gPlayerAvatar.abStartSelectHistory = newAbStartHistory;
    gPlayerAvatar.lastSpinTile = 0;

    for (i = 0; i < ARRAY_COUNT(gPlayerAvatar.dirTimerHistory); i++)
        gPlayerAvatar.dirTimerHistory[i] = 0;

    for (i = 0; i < ARRAY_COUNT(gPlayerAvatar.abStartSelectTimerHistory); i++)
        gPlayerAvatar.abStartSelectTimerHistory[i] = 0;
}

void Bike_UpdateBikeCounterSpeed(u8 counter)
{
    gPlayerAvatar.bikeFrameCounter = counter;
    gPlayerAvatar.bikeSpeed = gPlayerAvatar.bikeFrameCounter + (gPlayerAvatar.bikeFrameCounter >> 1); // lazy way of multiplying by 1.5.
}

static void Bike_SetBikeStill(void)
{
    gPlayerAvatar.bikeFrameCounter = 0;
    gPlayerAvatar.bikeSpeed = PLAYER_SPEED_STANDING;
}

enum PlayerSpeed GetPlayerSpeed(void)
{
    // because the player pressed a direction, it won't ever return a speed of 0 since this function returns the player's current speed.
    enum PlayerSpeed machSpeeds[3];

    memcpy(machSpeeds, sMeowmodeSpeeds, sizeof(machSpeeds));

    if (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_MEOW_MODE)
        return machSpeeds[gPlayerAvatar.bikeFrameCounter];
    else if (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_SUS_MODE)
        return PLAYER_SPEED_FASTER;
    else if (gPlayerAvatar.flags & (PLAYER_AVATAR_FLAG_SURFING | PLAYER_AVATAR_FLAG_DASH))
        return PLAYER_SPEED_FAST;
    else
        return PLAYER_SPEED_NORMAL;
}

void Bike_HandleBumpySlopeJump(void)
{
    s16 x, y;
    u8 tileBehavior;

    if (gPlayerAvatar.flags & PLAYER_AVATAR_FLAG_SUS_MODE)
    {
        PlayerGetDestCoords(&x, &y);
        tileBehavior = MapGridGetMetatileBehaviorAt(x, y);
        if (MetatileBehavior_IsBumpySlope(tileBehavior))
        {
            gPlayerAvatar.susmodeState = ACRO_STATE_WHEELIE_STANDING;
            PlayerUseSusmodeOnBumpySlope(GetPlayerMovementDirection());
        }
    }
}

bool32 IsRunningDisallowed(u8 metatile)
{
    if ((OW_RUNNING_INDOORS == GEN_3 && !gMapHeader.allowRunning) || IsRunningDisallowedByMetatile(metatile) == TRUE)
        return TRUE;

    return FALSE;
}
