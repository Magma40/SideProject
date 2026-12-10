#pragma once

namespace BezierCurve
{
    struct FControlPoint
    {
        FControlPoint(const FVector& InPosition = FVector::ZeroVector,
            const FVector& InTangent = FVector::ZeroVector)
        {
            Position = InPosition;
            Tangent = InTangent;
        }
        
        FVector Position = FVector::ZeroVector;
        FVector Tangent = FVector::ZeroVector; // Handle offset, in cm
    };

    struct FBuiltCurve
    {
        TArray<FControlPoint> Points;

        // One entry at the start, then SamplesPerSegment entries per cubic.
        TArray<double> DistancesCm;
        int32 SamplesPerSegment = 20;
        bool bClosed = false;

        double GetLengthCm() const
        {
            return DistancesCm.IsEmpty() 
            ? 0.0 
            : DistancesCm.Last();
        }
    };

    struct FCurveSample
    {
        FVector Position = FVector::ZeroVector;
        FVector Forward = FVector::ForwardVector;
        int32 SegmentIndex = INDEX_NONE;
        double T = 0.0;
    };

    inline FVector GetPosition(const FControlPoint& A, 
        const FControlPoint& B, 
        double T)
    {
        T = FMath::Clamp(T, 0.0, 1.0);
        const double U = 1.0 - T;

        return A.Position                 * (U * U * U)
             + (A.Position + A.Tangent)   * (3.0 * U * U * T)
             + (B.Position - B.Tangent)   * (3.0 * U * T * T)
             + B.Position                 * (T * T * T);
    }

    inline FVector GetDerivative(const FControlPoint& A, 
        const FControlPoint& B, 
        double T)
    {
        T = FMath::Clamp(T, 0.0, 1.0);
        const double U = 1.0 - T;
        const FVector Middle = (B.Position - B.Tangent)
                             - (A.Position + A.Tangent);

        return A.Tangent * (3.0 * U * U)
             + Middle    * (6.0 * U * T)
             + B.Tangent * (3.0 * T * T);
    }

    inline FBuiltCurve BuildBezierCurve(const TArray<FControlPoint>& InControlPoints,
        const bool bClosed = false,
        const int32 SamplesPerSegment = 20)
    {
        FBuiltCurve Curve;
        Curve.Points = InControlPoints;
        Curve.bClosed = bClosed;
        Curve.SamplesPerSegment = FMath::Max(1, SamplesPerSegment);

        const int32 Num = Curve.Points.Num();
        
        if (Num == 0)
        {
            return Curve;
        }

        Curve.DistancesCm.Add(0.0);
        const int32 NumSegments = Num < 2 ? 0 : (bClosed ? Num : Num - 1);
        double Distance = 0.0;

        for (int32 S = 0; S < NumSegments; ++S)
        {
            const FControlPoint& A = Curve.Points[S];
            const FControlPoint& B = Curve.Points[(S + 1) % Num];
            FVector Previous = A.Position;

            for (int32 I = 1; I <= Curve.SamplesPerSegment; ++I)
            {
                const double T = double(I) / Curve.SamplesPerSegment;
                const FVector Current = GetPosition(A, B, T);
                Distance += FVector::Dist(Previous, Current);
                Curve.DistancesCm.Add(Distance);
                Previous = Current;
            }
        }
        
        return Curve;
    }

    inline bool SampleAtDistance(const FBuiltCurve& Curve, 
        double DistanceCm, 
        FCurveSample& Out)
    {
        Out = FCurveSample{};
        
        if (Curve.Points.IsEmpty())
        {
            return false;
        }

        const FControlPoint& First = Curve.Points[0];
        const double Length = Curve.GetLengthCm();
        
        if (Length <= UE_SMALL_NUMBER)
        {
            Out.Position = First.Position;
            
            if (!First.Tangent.IsNearlyZero())
            {
                Out.Forward = First.Tangent.GetSafeNormal();
            }
            
            return true;
        }

        // Open curves clamp; closed curves support multiple laps and reverse travel.
        double D = FMath::Clamp(DistanceCm, 0.0, Length);
        
        if (Curve.bClosed)
        {
            D = FMath::Fmod(DistanceCm, Length);
            
            if (D < 0.0)
            {
                D += Length;
            }
        }

        const int32 Hi = FMath::Clamp(
            Algo::LowerBound(Curve.DistancesCm, D),
            1, Curve.DistancesCm.Num() - 1);
        
        const int32 Lo = Hi - 1;
        const double Span = Curve.DistancesCm[Hi] - Curve.DistancesCm[Lo];
        const double Alpha = Span > 0.0 ? (D - Curve.DistancesCm[Lo]) / Span : 0.0;

        const int32 Steps = Curve.SamplesPerSegment;
        Out.SegmentIndex = Lo / Steps;
        Out.T = (double(Lo % Steps) + Alpha) / Steps;

        const FControlPoint& A = Curve.Points[Out.SegmentIndex];
        const FControlPoint& B =
            Curve.Points[(Out.SegmentIndex + 1) % Curve.Points.Num()];

        Out.Position = GetPosition(A, B, Out.T);
        FVector Direction = GetDerivative(A, B, Out.T);
        
        if (!Direction.Normalize())
        {
            // Zero handles are valid. Use the local chord at a stationary point.
            Direction = GetPosition(A, B, Out.T + 0.001)
                      - GetPosition(A, B, Out.T - 0.001);
            
            if (!Direction.Normalize())
            {
                Direction = FVector::ForwardVector;
            }
        }
        
        Out.Forward = Direction;
        
        return true;
    }
    
    inline bool FindClosestPointXY(
        const FBuiltCurve& Curve,
        const FTransform& CurveToWorld,
        const FVector& TargetWorld,
        FCurveSample& OutSample)
        {
            OutSample = FCurveSample{};

            const int32 Num = Curve.Points.Num();
            if (Num == 0)
            {
                return false;
            }

            if (Num == 1)
            {
                OutSample.Position = Curve.Points[0].Position;
                OutSample.Forward = Curve.Points[0].Tangent.GetSafeNormal();
                return true;
            }

            const int32 NumSegments = Curve.bClosed ? Num : Num - 1;
            const int32 Steps = FMath::Max(1, Curve.SamplesPerSegment);
            const FVector2D TargetXY(TargetWorld.X, TargetWorld.Y);

            auto WorldXY = [&CurveToWorld](const FVector& Local)
            {
                const FVector World = CurveToWorld.TransformPosition(Local);
                return FVector2D(World.X, World.Y);
            };

            int32 BestSegment = 0;
            int32 BestStep = 0;
            double BestAlpha = 0.0;
            double BestChordDistSq = TNumericLimits<double>::Max();

            for (int32 S = 0; S < NumSegments; ++S)
            {
                const FControlPoint& A = Curve.Points[S];
                const FControlPoint& B = Curve.Points[(S + 1) % Num];

                FVector2D Start = WorldXY(A.Position);

                for (int32 I = 0; I < Steps; ++I)
                {
                    const double EndT = double(I + 1) / Steps;
                    const FVector2D End = WorldXY(GetPosition(A, B, EndT));
                    const FVector2D Chord = End - Start;
                    const double LengthSq = Chord.SizeSquared();

                    const double Alpha = LengthSq > UE_SMALL_NUMBER
                        ? FMath::Clamp(
                            FVector2D::DotProduct(TargetXY - Start, Chord) / LengthSq,
                            0.0, 1.0)
                        : 0.0;

                    const double DistSq =
                        (Start + Chord * Alpha - TargetXY).SizeSquared();

                    if (DistSq < BestChordDistSq)
                    {
                        BestChordDistSq = DistSq;
                        BestSegment = S;
                        BestStep = I;
                        BestAlpha = Alpha;
                    }

                    Start = End;
                }
            }

            const FControlPoint& A = Curve.Points[BestSegment];
            const FControlPoint& B = Curve.Points[(BestSegment + 1) % Num];

            auto DistanceSqAt = [&](double T)
            {
                return (WorldXY(GetPosition(A, B, T)) - TargetXY).SizeSquared();
            };

            double Lo = double(BestStep) / Steps;
            double Hi = double(BestStep + 1) / Steps;
            double BestT = (BestStep + BestAlpha) / Steps;
            double BestDistSq = DistanceSqAt(BestT);

            auto Consider = [&](double T)
            {
                const double D = DistanceSqAt(T);
                if (D < BestDistSq)
                {
                    BestDistSq = D;
                    BestT = T;
                }
            };

            // Explicitly test endpoints so an open curve can stop exactly at either end.
            Consider(Lo);
            Consider(Hi);

            for (int32 I = 0; I < 10; ++I)
            {
                const double Third = (Hi - Lo) / 3.0;
                const double Left = Lo + Third;
                const double Right = Hi - Third;

                if (DistanceSqAt(Left) <= DistanceSqAt(Right))
                    Hi = Right;
                else
                    Lo = Left;
            }

            Consider((Lo + Hi) * 0.5);

            // Same convention as SampleAtDistance: position and forward are LOCAL.
            OutSample.SegmentIndex = BestSegment;
            OutSample.T = BestT;
            OutSample.Position = GetPosition(A, B, BestT);
            OutSample.Forward = GetDerivative(A, B, BestT).GetSafeNormal();
            return true;
        }

}
