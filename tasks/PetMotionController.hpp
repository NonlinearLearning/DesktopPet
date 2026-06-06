/**
 * @file PetMotionController.hpp
 * @brief 桌宠动作控制器。
 */
#pragma once

#include <cstdint>

#include "../app/PetSnapshot.hpp"
#include "../drivers/ServoDriver.hpp"

namespace Tasks
{
    struct PetMotionPhase {
        float LeftFront;
        float RightFront;
        float LeftRear;
        float RightRear;
        float Tail;
        std::uint16_t HoldMilliseconds;
    };

    class PetMotionController
    {
    public:
        static constexpr std::uint8_t kMoveRepeatCount = 2U;
        static constexpr std::uint8_t kTurnRepeatCount = 4U;
        static constexpr std::uint8_t kSwingRepeatCount = 3U;
        static constexpr std::uint8_t kHelloRepeatCount = 4U;

        PetMotionController();

        bool Attach(Drivers::ServoDriver *leftFront,
                    Drivers::ServoDriver *rightFront,
                    Drivers::ServoDriver *leftRear,
                    Drivers::ServoDriver *rightRear,
                    Drivers::ServoDriver *tail);

        void Initialize();
        void SetCommand(PetCommand command);
        bool Update(const PetSnapshot &state, std::uint16_t elapsedMilliseconds);
        PetCommand GetCurrentCommand() const;
        bool IsBusy() const;

    private:
        Drivers::ServoDriver *LeftFrontLeg;
        Drivers::ServoDriver *RightFrontLeg;
        Drivers::ServoDriver *LeftRearLeg;
        Drivers::ServoDriver *RightRearLeg;
        Drivers::ServoDriver *TailServo;
        PetCommand CurrentCommand;
        std::uint8_t PhaseIndex;
        std::uint16_t PhaseElapsedMilliseconds;
        std::uint16_t TailPhaseElapsedMilliseconds;
        float TailAngle;
        bool TailDirection;
        std::uint8_t RepetitionCount;
        bool CommandBusy;
        bool SequenceComplete;
        bool IsAttached;

        void ApplyPose(const PetMotionPhase &phase);
        std::uint8_t GetPhaseCount(PetCommand command) const;
        PetMotionPhase GetPhase(PetCommand command, std::uint8_t index) const;
        std::uint16_t ResolveHoldMilliseconds(const PetSnapshot &state, const PetMotionPhase &phase) const;
        std::uint8_t GetRepeatLimit(PetCommand command, bool continuousMotion) const;
        bool ShouldAutoComplete(PetCommand command) const;
        void UpdateTail(const PetSnapshot &state, std::uint16_t elapsedMilliseconds);
        static PetMotionPhase MakePhase(float lf, float rf, float lr, float rr, std::uint16_t hold);
        static PetMotionPhase MakePhase(float lf, float rf, float lr, float rr, float tail, std::uint16_t hold);
    };

    inline PetMotionPhase PetMotionController::MakePhase(float lf, float rf, float lr, float rr, std::uint16_t hold)
    {
        PetMotionPhase phase = {};
        phase.LeftFront = lf;
        phase.RightFront = rf;
        phase.LeftRear = lr;
        phase.RightRear = rr;
        phase.Tail = 90.0F;
        phase.HoldMilliseconds = hold;
        return phase;
    }

    inline PetMotionPhase PetMotionController::MakePhase(float lf, float rf, float lr, float rr, float tail, std::uint16_t hold)
    {
        PetMotionPhase phase = MakePhase(lf, rf, lr, rr, hold);
        phase.Tail = tail;
        return phase;
    }

    inline PetMotionController::PetMotionController()
        : LeftFrontLeg(nullptr),
          RightFrontLeg(nullptr),
          LeftRearLeg(nullptr),
          RightRearLeg(nullptr),
          TailServo(nullptr),
          CurrentCommand(PetCommand::Stand),
          PhaseIndex(0U),
          PhaseElapsedMilliseconds(0U),
          TailPhaseElapsedMilliseconds(0U),
          TailAngle(90.0F),
          TailDirection(true),
          RepetitionCount(0U),
          CommandBusy(false),
          SequenceComplete(false),
          IsAttached(false)
    {
    }

    inline bool PetMotionController::Attach(Drivers::ServoDriver *leftFront,
                                            Drivers::ServoDriver *rightFront,
                                            Drivers::ServoDriver *leftRear,
                                            Drivers::ServoDriver *rightRear,
                                            Drivers::ServoDriver *tail)
    {
        if (leftFront == nullptr || rightFront == nullptr || leftRear == nullptr || rightRear == nullptr || tail == nullptr) {
            return false;
        }

        LeftFrontLeg = leftFront;
        RightFrontLeg = rightFront;
        LeftRearLeg = leftRear;
        RightRearLeg = rightRear;
        TailServo = tail;
        IsAttached = true;
        return true;
    }

    inline void PetMotionController::Initialize()
    {
        if (!IsAttached) {
            return;
        }

        CurrentCommand = PetCommand::Stand;
        PhaseIndex = 0U;
        PhaseElapsedMilliseconds = 0U;
        TailPhaseElapsedMilliseconds = 0U;
        TailAngle = 90.0F;
        TailDirection = true;
        RepetitionCount = 0U;
        CommandBusy = false;
        SequenceComplete = false;
        ApplyPose(GetPhase(CurrentCommand, 0U));
    }

    inline void PetMotionController::SetCommand(PetCommand command)
    {
        if (!IsAttached) {
            return;
        }

        CurrentCommand = command;
        PhaseIndex = 0U;
        PhaseElapsedMilliseconds = 0U;
        RepetitionCount = 0U;
        CommandBusy = true;
        SequenceComplete = false;
        PetMotionPhase phase = GetPhase(CurrentCommand, 0U);
        phase.Tail = TailAngle;
        ApplyPose(phase);
    }

    inline bool PetMotionController::Update(const PetSnapshot &state, std::uint16_t elapsedMilliseconds)
    {
        if (!IsAttached) {
            return false;
        }

        UpdateTail(state, elapsedMilliseconds);

        PetMotionPhase phase = GetPhase(CurrentCommand, PhaseIndex);
        phase.Tail = TailAngle;
        ApplyPose(phase);

        if (!CommandBusy) {
            return false;
        }

        const std::uint16_t hold = ResolveHoldMilliseconds(state, phase);
        PhaseElapsedMilliseconds = static_cast<std::uint16_t>(PhaseElapsedMilliseconds + elapsedMilliseconds);
        if (PhaseElapsedMilliseconds < hold) {
            return false;
        }

        PhaseElapsedMilliseconds = 0U;
        ++PhaseIndex;

        if (PhaseIndex < GetPhaseCount(CurrentCommand)) {
            return false;
        }

        PhaseIndex = 0U;
        ++RepetitionCount;

        const std::uint8_t repeatLimit = GetRepeatLimit(CurrentCommand, state.ContinuousMotion);
        if ((repeatLimit > 0U && RepetitionCount >= repeatLimit) || ShouldAutoComplete(CurrentCommand)) {
            CurrentCommand = PetCommand::Stand;
            RepetitionCount = 0U;
            CommandBusy = false;
            SequenceComplete = true;
            PetMotionPhase standPhase = GetPhase(CurrentCommand, 0U);
            standPhase.Tail = TailAngle;
            ApplyPose(standPhase);
            SequenceComplete = false;
            return true;
        }

        return false;
    }

    inline PetCommand PetMotionController::GetCurrentCommand() const
    {
        return CurrentCommand;
    }

    inline bool PetMotionController::IsBusy() const
    {
        return CommandBusy;
    }

    inline void PetMotionController::ApplyPose(const PetMotionPhase &phase)
    {
        LeftFrontLeg->SetAngle(phase.LeftFront);
        RightFrontLeg->SetAngle(phase.RightFront);
        LeftRearLeg->SetAngle(phase.LeftRear);
        RightRearLeg->SetAngle(phase.RightRear);
        TailServo->SetAngle(phase.Tail);
    }

    inline std::uint8_t PetMotionController::GetPhaseCount(PetCommand command) const
    {
        switch (command) {
            case PetCommand::RelaxedGetDown:
            case PetCommand::Sit:
            case PetCommand::GetDown:
                return 2U;
            case PetCommand::Stand:
                return 1U;
            case PetCommand::Forward:
            case PetCommand::Backward:
                return 8U;
            case PetCommand::TurnLeft:
            case PetCommand::TurnRight:
                return 4U;
            case PetCommand::Swing:
                return 3U;
            case PetCommand::JumpForward:
            case PetCommand::JumpBackward:
                return 3U;
            case PetCommand::Hello:
                return 2U;
            case PetCommand::Stretch:
                return 5U;
            case PetCommand::LegStretch:
                return 8U;
        }

        return 1U;
    }

    inline PetMotionPhase PetMotionController::GetPhase(PetCommand command, std::uint8_t index) const
    {
        switch (command) {
            case PetCommand::RelaxedGetDown:
                return (index == 0U)
                           ? MakePhase(20.0F, 20.0F, 90.0F, 90.0F, 80U)
                           : MakePhase(20.0F, 20.0F, 160.0F, 160.0F, 80U);

            case PetCommand::Sit:
                return (index == 0U)
                           ? MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 80U)
                           : MakePhase(90.0F, 90.0F, 20.0F, 20.0F, 80U);

            case PetCommand::Stand:
                return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 80U);

            case PetCommand::GetDown:
                return (index == 0U)
                           ? MakePhase(20.0F, 20.0F, 90.0F, 90.0F, 80U)
                           : MakePhase(20.0F, 20.0F, 20.0F, 20.0F, 80U);

            case PetCommand::Forward:
                switch (index) {
                    case 0U:
                        return MakePhase(90.0F, 45.0F, 45.0F, 90.0F, 1U);
                    case 1U:
                        return MakePhase(135.0F, 45.0F, 45.0F, 135.0F, 1U);
                    case 2U:
                        return MakePhase(135.0F, 90.0F, 90.0F, 135.0F, 1U);
                    case 3U:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                    case 4U:
                        return MakePhase(45.0F, 90.0F, 90.0F, 45.0F, 1U);
                    case 5U:
                        return MakePhase(45.0F, 135.0F, 135.0F, 45.0F, 1U);
                    case 6U:
                        return MakePhase(90.0F, 135.0F, 135.0F, 90.0F, 1U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                }

            case PetCommand::Backward:
                switch (index) {
                    case 0U:
                        return MakePhase(90.0F, 135.0F, 135.0F, 90.0F, 1U);
                    case 1U:
                        return MakePhase(45.0F, 135.0F, 135.0F, 45.0F, 1U);
                    case 2U:
                        return MakePhase(45.0F, 90.0F, 90.0F, 45.0F, 1U);
                    case 3U:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                    case 4U:
                        return MakePhase(135.0F, 90.0F, 90.0F, 135.0F, 1U);
                    case 5U:
                        return MakePhase(135.0F, 45.0F, 45.0F, 135.0F, 1U);
                    case 6U:
                        return MakePhase(90.0F, 45.0F, 45.0F, 90.0F, 1U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                }

            case PetCommand::TurnLeft:
                switch (index) {
                    case 0U:
                        return MakePhase(90.0F, 45.0F, 135.0F, 90.0F, 1U);
                    case 1U:
                        return MakePhase(45.0F, 45.0F, 135.0F, 135.0F, 1U);
                    case 2U:
                        return MakePhase(45.0F, 90.0F, 90.0F, 135.0F, 1U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                }

            case PetCommand::TurnRight:
                switch (index) {
                    case 0U:
                        return MakePhase(45.0F, 90.0F, 90.0F, 135.0F, 1U);
                    case 1U:
                        return MakePhase(45.0F, 45.0F, 135.0F, 135.0F, 1U);
                    case 2U:
                        return MakePhase(90.0F, 45.0F, 135.0F, 90.0F, 1U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                }

            case PetCommand::Swing:
                switch (index) {
                    case 0U:
                        return MakePhase(30.0F, 30.0F, 30.0F, 30.0F, 1U);
                    case 1U:
                        return MakePhase(150.0F, 150.0F, 150.0F, 150.0F, 1U);
                    default:
                        return MakePhase(30.0F, 30.0F, 30.0F, 30.0F, 1U);
                }

            case PetCommand::JumpForward:
                switch (index) {
                    case 0U:
                        return MakePhase(140.0F, 90.0F, 90.0F, 35.0F, 1U);
                    case 1U:
                        return MakePhase(140.0F, 140.0F, 35.0F, 35.0F, 1U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 80U);
                }

            case PetCommand::JumpBackward:
                switch (index) {
                    case 0U:
                        return MakePhase(140.0F, 90.0F, 90.0F, 35.0F, 1U);
                    case 1U:
                        return MakePhase(140.0F, 140.0F, 35.0F, 35.0F, 1U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 80U);
                }

            case PetCommand::Hello:
                switch (index) {
                    case 0U:
                        return MakePhase(90.0F, 0.0F, 20.0F, 45.0F, 80U);
                    default:
                        return MakePhase(90.0F, 45.0F, 20.0F, 45.0F, 1U);
                }

            case PetCommand::Stretch:
                switch (index) {
                    case 0U:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 80U);
                    case 1U:
                        return MakePhase(10.0F, 10.0F, 90.0F, 90.0F, 1U);
                    case 2U:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                    case 3U:
                        return MakePhase(90.0F, 90.0F, 170.0F, 170.0F, 1U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 1U);
                }

            case PetCommand::LegStretch:
                switch (index) {
                    case 0U:
                        return MakePhase(90.0F, 20.0F, 90.0F, 110.0F, 60U);
                    case 1U:
                        return MakePhase(90.0F, 20.0F, 180.0F, 110.0F, 1U);
                    case 2U:
                        return MakePhase(90.0F, 20.0F, 150.0F, 110.0F, 100U);
                    case 3U:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 60U);
                    case 4U:
                        return MakePhase(20.0F, 90.0F, 110.0F, 90.0F, 60U);
                    case 5U:
                        return MakePhase(20.0F, 90.0F, 110.0F, 180.0F, 1U);
                    case 6U:
                        return MakePhase(20.0F, 90.0F, 110.0F, 150.0F, 100U);
                    default:
                        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 60U);
                }
        }

        return MakePhase(90.0F, 90.0F, 90.0F, 90.0F, 80U);
    }

    inline std::uint16_t PetMotionController::ResolveHoldMilliseconds(const PetSnapshot &state, const PetMotionPhase &phase) const
    {
        switch (CurrentCommand) {
            case PetCommand::Forward:
            case PetCommand::Backward:
            case PetCommand::TurnLeft:
            case PetCommand::TurnRight:
            case PetCommand::JumpForward:
            case PetCommand::JumpBackward:
                return state.MoveDelayMilliseconds;

            case PetCommand::Swing:
            case PetCommand::Hello:
                return static_cast<std::uint16_t>(phase.HoldMilliseconds * state.SwingDelayMilliseconds);

            case PetCommand::Stretch:
                if (phase.HoldMilliseconds <= 1U) {
                    return 15U;
                }
                return phase.HoldMilliseconds;

            case PetCommand::LegStretch:
                if (phase.HoldMilliseconds <= 1U) {
                    return 180U;
                }
                return phase.HoldMilliseconds;

            default:
                return phase.HoldMilliseconds;
        }
    }

    inline std::uint8_t PetMotionController::GetRepeatLimit(PetCommand command, bool continuousMotion) const
    {
        switch (command) {
            case PetCommand::RelaxedGetDown:
            case PetCommand::Sit:
            case PetCommand::Stand:
            case PetCommand::GetDown:
                return 1U;

            case PetCommand::Forward:
            case PetCommand::Backward:
                return continuousMotion ? 0U : kMoveRepeatCount;

            case PetCommand::TurnLeft:
            case PetCommand::TurnRight:
                return continuousMotion ? 0U : kTurnRepeatCount;

            case PetCommand::Swing:
                return kSwingRepeatCount;

            case PetCommand::Hello:
                return kHelloRepeatCount;

            default:
                return 0U;
        }
    }

    inline bool PetMotionController::ShouldAutoComplete(PetCommand command) const
    {
        switch (command) {
            case PetCommand::JumpForward:
            case PetCommand::JumpBackward:
            case PetCommand::Stretch:
            case PetCommand::LegStretch:
                return RepetitionCount >= 1U;
            default:
                return false;
        }
    }

    inline void PetMotionController::UpdateTail(const PetSnapshot &state, std::uint16_t elapsedMilliseconds)
    {
        if (!state.TailEnabled) {
            TailAngle = 90.0F;
            TailPhaseElapsedMilliseconds = 0U;
            return;
        }

        TailPhaseElapsedMilliseconds = static_cast<std::uint16_t>(TailPhaseElapsedMilliseconds + elapsedMilliseconds);
        const std::uint16_t tailHold =
            (state.SwingDelayMilliseconds < 3U) ? 60U : static_cast<std::uint16_t>(state.SwingDelayMilliseconds * 20U);
        if (TailPhaseElapsedMilliseconds < tailHold) {
            return;
        }

        TailPhaseElapsedMilliseconds = 0U;
        if (TailDirection) {
            TailAngle = static_cast<float>(TailAngle + 10.0F);
            if (TailAngle >= 150.0F) {
                TailAngle = 150.0F;
                TailDirection = false;
            }
        } else {
            TailAngle = static_cast<float>(TailAngle - 10.0F);
            if (TailAngle <= 30.0F) {
                TailAngle = 30.0F;
                TailDirection = true;
            }
        }
    }
}
