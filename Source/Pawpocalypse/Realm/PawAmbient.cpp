#include "Realm/PawAmbient.h"

#include "Render/PawFxCanvas.h"
#include "Render/PawSpriteAtlas.h"
#include "Render/PawSpriteRenderer.h"

#include <cmath>
#include <cstdlib>

// Each realm below is its concept's live() and air() (the artifact's Realm<N>-*.dc.html; tools/art/realms/r<N>_*.js keeps
// the still parts), in the concept's units and order: Low is the concept's live layer and the shadows, High its air layer.
namespace
{
	constexpr double W = FPawAmbient::ConceptW;
	constexpr double H = FPawAmbient::ConceptH;
	constexpr double TAU = UE_DOUBLE_TWO_PI;
	constexpr double Pi = UE_DOUBLE_PI;

	double Wrap(double V, double M) { return std::fmod(std::fmod(V, M) + M, M); }

	// A concept colour: sRGB bytes and a straight alpha (FPawFxCanvas's colours are Godot's: sRGB floats).
	FLinearColor Rgb(uint32 Hex, double A = 1.0)
	{
		return FLinearColor(((Hex >> 16) & 255) / 255.0f, ((Hex >> 8) & 255) / 255.0f, (Hex & 255) / 255.0f,
			static_cast<float>(FMath::Clamp(A, 0.0, 1.0)));
	}
	FLinearColor Rgba(int32 R, int32 G, int32 B, double A)
	{
		return FLinearColor(R / 255.0f, G / 255.0f, B / 255.0f, static_cast<float>(FMath::Clamp(A, 0.0, 1.0)));
	}
	FLinearColor Lerp(const FLinearColor& A, const FLinearColor& B, double K)
	{
		const float F = static_cast<float>(K);
		return FLinearColor(A.R + (B.R - A.R) * F, A.G + (B.G - A.G) * F, A.B + (B.B - A.B) * F, A.A + (B.A - A.A) * F);
	}
	const FLinearColor Ink = Rgb(0x2B2233);

	using FPts = TArray<FVector2D, TInlineAllocator<96>>;

	// The concept's canvas calls on an FPawFxCanvas, in concept units.
	struct FPen
	{
		FPawFxCanvas* C;
		double S, X0, Y0;
		FVector2D P(double X, double Y) const { return FVector2D(X0 + X * S, Y0 + Y * S); }
		static FVector2D Turn(double X, double Y, double A) { const double Co = std::cos(A), Si = std::sin(A); return FVector2D(X * Co - Y * Si, X * Si + Y * Co); }
		int32 Segments(double R) const { return FMath::Clamp(static_cast<int32>(R * S * 0.35) + 8, 8, 48); }

		void Ellipse(double X, double Y, double RX, double RY, double Rot, const FLinearColor& Col) const
		{
			if (Col.A <= 0.0f || RX <= 0.0 || RY <= 0.0) return;
			FPts Pts;
			const int32 N = Segments(FMath::Max(RX, RY));
			for (int32 I = 0; I < N; ++I) { const double A = TAU * I / N; const FVector2D V = Turn(std::cos(A) * RX, std::sin(A) * RY, Rot); Pts.Add(P(X + V.X, Y + V.Y)); }
			C->Polygon(Pts, Col);
		}
		void Dot(double X, double Y, double R, const FLinearColor& Col) const { Ellipse(X, Y, R, R, 0.0, Col); }
		void EllipseLine(double X, double Y, double RX, double RY, double Rot, double Wd, const FLinearColor& Col) const
		{
			if (Col.A <= 0.0f || RX <= 0.0 || RY <= 0.0) return;
			FPts Pts;
			const int32 N = Segments(FMath::Max(RX, RY));
			for (int32 I = 0; I <= N + 1; ++I) { const double A = TAU * I / N; const FVector2D V = Turn(std::cos(A) * RX, std::sin(A) * RY, Rot); Pts.Add(P(X + V.X, Y + V.Y)); }
			C->Polyline(Pts, Col, Wd * S);
		}
		void Ring(double X, double Y, double R, double Wd, const FLinearColor& Col) const { EllipseLine(X, Y, R, R, 0.0, Wd, Col); }
		// The concept's glow(): a radial gradient from Col at the centre to clear at R (a fan as fine as its size needs: the
		// canvas's FeatherDisc is 192 triangles, too many for a mote's glow).
		void Soft(double X, double Y, double R, const FLinearColor& Col) const
		{
			if (Col.A <= 0.0f || R <= 0.0) return;
			SoftEllipse(X, Y, R, R, Col);
		}
		void SoftEllipse(double X, double Y, double RX, double RY, const FLinearColor& Col) const
		{
			if (Col.A <= 0.0f) return;
			FPts Pts;
			TArray<FLinearColor, TInlineAllocator<96>> Cols;
			const FLinearColor Clear(Col.R, Col.G, Col.B, 0.0f);
			Pts.Add(P(X, Y)); Cols.Add(Col);
			const int32 N = Segments(FMath::Max(RX, RY));
			for (int32 I = 0; I <= N; ++I) { const double A = TAU * I / N; Pts.Add(P(X + std::cos(A) * RX, Y + std::sin(A) * RY)); Cols.Add(Clear); }
			C->Polygon(Pts, Cols);
		}
		void Line(double XA, double YA, double XB, double YB, double Wd, const FLinearColor& Col) const
		{
			if (Col.A <= 0.0f) return;
			C->Line(P(XA, YA), P(XB, YB), Col, Wd * S);
		}
		void Poly(const FPts& Concept, const FLinearColor& Col) const
		{
			FPts Pts;
			for (const FVector2D& V : Concept) Pts.Add(P(V.X, V.Y));
			C->Polygon(Pts, Col);
		}
		void Stroke(const FPts& Concept, double Wd, const FLinearColor& Col) const
		{
			if (Col.A <= 0.0f) return;
			FPts Pts;
			for (const FVector2D& V : Concept) Pts.Add(P(V.X, V.Y));
			C->Polyline(Pts, Col, Wd * S);
		}
		// The concepts' four-point sparkle.
		void Star(double X, double Y, double R, const FLinearColor& Col) const
		{
			if (Col.A <= 0.0f) return;
			FPts Pts;
			Pts.Add(P(X, Y));
			for (int32 I = 0; I <= 8; ++I) { const double Rad = I % 2 == 0 ? R : R * 0.3, A = (I % 8) / 8.0 * TAU - Pi / 2.0; Pts.Add(P(X + std::cos(A) * Rad, Y + std::sin(A) * Rad)); }
			C->Polygon(Pts, Col);
		}
	};

	// Closes an outline for a stroke: its first two points again (copied first: adding an array's own element may move it).
	void Close(FPts& Pts)
	{
		const FVector2D A = Pts[0], B = Pts[1];
		Pts.Add(A);
		Pts.Add(B);
	}

	// A quadratic and a cubic curve, as points (concept units).
	void Quad(FPts& Out, FVector2D A, FVector2D Q, FVector2D B, int32 N)
	{
		for (int32 I = Out.Num() ? 1 : 0; I <= N; ++I) { const double U = static_cast<double>(I) / N, V = 1.0 - U; Out.Add(A * (V * V) + Q * (2.0 * V * U) + B * (U * U)); }
	}
	void Cubic(FPts& Out, FVector2D A, FVector2D B, FVector2D C, FVector2D D, int32 N)
	{
		for (int32 I = Out.Num() ? 1 : 0; I <= N; ++I) { const double U = static_cast<double>(I) / N, V = 1.0 - U; Out.Add(A * (V * V * V) + B * (3.0 * V * V * U) + C * (3.0 * V * U * U) + D * (U * U * U)); }
	}

	// The drawings (tools/art/realms: each sprite's name and r, its half-size in concept units).
	enum ESprite : int32
	{
		ButterflyYellow, ButterflyPink, ParkPads, KoiOrange, KoiWhite, ShirtCoral, TowelYellow, ShirtWhite, TowelBlue, Duck, Yarn,
		PortalHole, Sock, Fish, Clock, Cup, Hopper, KibbleBone, KibbleRound, Scoop, Planet, SpriteCount
	};
	struct FSpriteDef { const TCHAR* Name; double R; };
	const FSpriteDef SpriteDefs[SpriteCount] = {
		{ TEXT("amb_butterfly_yellow"), 18 }, { TEXT("amb_butterfly_pink"), 18 }, { TEXT("amb_park_pads"), 116 },
		{ TEXT("amb_koi_orange"), 24 }, { TEXT("amb_koi_white"), 24 }, { TEXT("amb_cloth_shirt_coral"), 34 },
		{ TEXT("amb_cloth_towel_yellow"), 28 }, { TEXT("amb_cloth_shirt_white"), 34 }, { TEXT("amb_cloth_towel_blue"), 28 },
		{ TEXT("amb_duck"), 28 }, { TEXT("amb_yarn"), 26 }, { TEXT("amb_portal_hole"), 90 }, { TEXT("amb_sock"), 40 },
		{ TEXT("amb_fish"), 34 }, { TEXT("amb_clock"), 30 }, { TEXT("amb_cup"), 32 }, { TEXT("amb_hopper"), 100 },
		{ TEXT("amb_kibble_bone"), 16 }, { TEXT("amb_kibble_round"), 9 }, { TEXT("amb_scoop"), 172 }, { TEXT("amb_planet"), 84 },
	};

	// Realm 2's puddles, 4's laundry and lights, 5's canal, 7's portals, 11's belts, 12's box (the concepts' constants).
	const double Puddles[6][4] = { { 300, 210, 90, 34 }, { 700, 170, 70, 26 }, { 560, 420, 110, 40 }, { 220, 470, 60, 24 }, { 880, 470, 80, 30 }, { 430, 620, 70, 22 } };
	constexpr double NX = 1010, NY = 540;
	const double Chimneys[3][2] = { { 150, 174 }, { 110, 564 }, { 930, 204 } };
	const FVector2D L0(690, 330), L1(870, 290);
	constexpr double CY0 = 600, CY1 = 690;
	const double Portals[4][3] = { { 150, 210, 62 }, { 1090, 560, 86 }, { 1060, 150, 54 }, { 210, 600, 58 } };
	constexpr double PCX = 520, PCY = 380;
	constexpr double B1A = 44, B1B = 128, B2A = 588, B2B = 672;
	constexpr double BX = 40, BY = 30, BW = 1200, BH = 660, BR = 90, RIMW = 34;

	bool InBox(double X, double Y)
	{
		if (X < BX || X > BX + BW || Y < BY || Y > BY + BH) return false;
		const double QX = FMath::Clamp(X, BX + BR, BX + BW - BR), QY = FMath::Clamp(Y, BY + BR, BY + BH - BR);
		return std::hypot(X - QX, Y - QY) <= BR;
	}
	// A rounded rect's outline, clockwise from its top edge, 8 points a corner.
	void RoundRect(FPts& Out, double X, double Y, double RW, double RH, double R)
	{
		const double Cx[4] = { X + RW - R, X + RW - R, X + R, X + R }, Cy[4] = { Y + R, Y + RH - R, Y + RH - R, Y + R };
		for (int32 K = 0; K < 4; ++K)
		{
			for (int32 I = 0; I <= 8; ++I)
			{
				const double A = -Pi / 2.0 + K * Pi / 2.0 + (Pi / 2.0) * I / 8.0;
				Out.Add(FVector2D(Cx[K] + std::cos(A) * R, Cy[K] + std::sin(A) * R));
			}
		}
	}
}

double FPawAmbient::FStream::operator()()
{
	A += 0x6D2B79F5u;
	uint32 T = (A ^ (A >> 15)) * (1u | A);
	T = (T + ((T ^ (T >> 7)) * (61u | T))) ^ T;
	return static_cast<double>(T ^ (T >> 14)) / 4294967296.0;
}

int32 FPawAmbient::RealmOf(const std::string& TierId)
{
	if (TierId.rfind("tier_", 0) != 0) return 0;
	const int32 N = std::atoi(TierId.c_str() + 5);
	return N >= 1 && N <= 12 ? N : 0;
}

TArray<TPair<FString, double>> FPawAmbient::SpriteTable()
{
	TArray<TPair<FString, double>> Out;
	for (const FSpriteDef& D : SpriteDefs) Out.Emplace(D.Name, D.R);
	return Out;
}

FPawAmbient::FPawAmbient()
{
	auto Add = [](FList& L, std::initializer_list<double> V, FLinearColor Col = FLinearColor::White)
	{
		FParticle P;
		int32 I = 0;
		for (double X : V) P.V[I++] = X;
		P.Col = Col;
		L.push_back(P);
	};
	{ // 1 Backyard
		FStream P(29);
		for (int32 I = 0; I < 26; ++I) { const double A = P() * W, B = 60 + P() * (H - 120), C = 0.5 + P(), D = P() * TAU; Add(Seeds, { A, B, C, D }); }
		for (int32 J = 0; J < 2; ++J) Add(Flies, { P() * TAU });
	}
	{ // 2 Alley
		FStream P(29);
		for (int32 I = 0; I < 16; ++I) { const double* Q = Puddles[I % 6]; const double A = Q[0] + (P() - 0.5) * Q[2] * 1.1, B = Q[1] + (P() - 0.5) * Q[3] * 0.9, C = 1.1 + P() * 1.4, D = P() * 3; Add(Drops, { A, B, C, D }); }
		for (int32 K = 0; K < 110; ++K) { const double A = P() * (W + 100), B = P() * (H + 40), C = 0.7 + P() * 0.6; Add(Rain, { A, B, C }); }
	}
	{ // 3 Park
		FStream P(29);
		const FLinearColor Leaf[4] = { Rgb(0x7CC66B), Rgb(0xA8D45A), Rgb(0xE3C34A), Rgb(0x5FB06A) };
		for (int32 I = 0; I < 30; ++I) { const double A = P() * W, B = P() * H, C = 0.5 + P() * 0.7, D = P() * TAU; Add(Fall, { A, B, C, D }, Leaf[static_cast<int32>(P() * 4)]); }
	}
	{ // 4 Rooftops
		FStream P(29);
		const FLinearColor CarCol[5] = { Rgb(0xE85D5D), Rgb(0x5DA9E8), Rgb(0xF2C14E), Rgb(0xE8E8F0), Rgb(0x7BD389) };
		for (int32 I = 0; I < 5; ++I) { const double A = P() * 400, C = 0.7 + P() * 0.6; Add(Cars, { A, I % 2 == 0 ? 1.0 : -1.0, NY + (I % 2 == 0 ? 78.0 : 128.0), C }, CarCol[I]); }
		for (int32 I = 0; I < 3; ++I) { const double A = P() * (W + 900), B = 120 + I * 220 + P() * 60, C = 0.7 + P() * 0.5; Add(CloudShadows, { A, B, C }); }
		for (int32 I = 0; I < 3; ++I) { const double A = P() * (W + 300), B = 120 + P() * 420, C = 0.7 + P() * 0.6, D = P() * TAU; Add(Birds, { A, B, C, D }); }
	}
	{ // 5 Sewers
		FStream P(29);
		for (int32 I = 0; I < 34; ++I) { const double A = P() * (W + 200), B = CY0 + 8 + P() * (CY1 - CY0 - 16), C = 0.6 + P() * 0.8, D = 30 + P() * 50, E = P() < 0.6 ? 1.0 : 0.0; Add(Streaks, { A, B, C, D, E }); }
		for (int32 I = 0; I < 12; ++I) { const double A = 60 + P() * (W - 120), B = CY0 + 14 + P() * (CY1 - CY0 - 28), C = 0.7 + P() * 0.6, D = P(); Add(Bubbles, { A, B, C, D }); }
		for (int32 I = 0; I < 44; ++I) { const double A = P() * W, B = P() * H, C = 0.5 + P(), D = P() * TAU, E = 1.4 + P() * 1.6; Add(Spores, { A, B, C, D, E }); }
	}
	{ // 6 Rival Cat Turf
		FStream P(29);
		for (int32 I = 0; I < 18; ++I) { const double A = P() * W, B = 80 + P() * (H - 160), C = 0.5 + P(), D = P() * TAU; Add(Tufts, { A, B, C, D }); }
		for (int32 I = 0; I < 50; ++I) { const double A = P() * W, B = P() * H, C = 0.3 + P(), D = P() * TAU; Add(Dust6, { A, B, C, D }); }
	}
	{ // 7 Portal Zone
		FStream P(29);
		for (int32 I = 0; I < 28; ++I) { const double* Pp = Portals[I % 4]; const double Sa = P() * TAU, Sd = Pp[2] + 12 + P() * 50, C = P() * TAU, D = 0.7 + P() * 1.2; Add(Sparks7, { Pp[0] + std::cos(Sa) * Sd, Pp[1] + std::sin(Sa) * Sd, C, D }); }
	}
	{ // 8 Mythic Realm (the order of the concept's calls: each cloud's place, its five puffs, then its motion)
		FStream P(29);
		const FLinearColor Haze = Rgb(0x6B4FA8), Violet = Rgb(0x3A2163), Rose = Rgb(0xE08BFF);
		const FLinearColor CC[10] = { Haze, Violet, Rose, Haze, Rgb(0x4B2E86), Rose, Haze, Violet, Rgb(0x5D3E9E), Rose };
		for (int32 Ci = 0; Ci < 10; ++Ci)
		{
			const bool bEdge = Ci < 7;
			const double Cx = bEdge ? (Ci % 2 ? W - 60 - P() * 220 : 60 + P() * 220) : 300 + P() * 520;
			const double Cy = bEdge ? 60 + P() * (H - 120) : 120 + P() * (H - 240);
			for (int32 Pp = 0; Pp < 5; ++Pp) { const double Dx = (P() - 0.5) * 160, Dy = (P() - 0.5) * 90, R = 60 + P() * 70; CloudPuffs.push_back(Dx); CloudPuffs.push_back(Dy); CloudPuffs.push_back(R); }
			const double Dr = 30 + P() * 60, Sp = 0.05 + P() * 0.06, Ph = P() * TAU, Al = bEdge ? 0.26 + P() * 0.12 : 0.12 + P() * 0.06;
			Add(Clouds, { Cx, Cy, Dr, Sp, Ph, Al }, CC[Ci]);
		}
		const FLinearColor MC[4] = { Rgb(0xF5C451), Rgb(0x7CF2FF), Rgb(0xCDB8FF), Rose };
		for (int32 I = 0; I < 130; ++I) { const double A = P() * (W + 80), B = static_cast<double>(static_cast<int32>(P() * 3)), C = (P() - 0.5) * 70, D = 12 + P() * 26, E = P() * TAU; const FLinearColor Col = MC[static_cast<int32>(P() * 4)]; const double F = 0.8 + P() * 1.4; Add(Motes, { A, B, C, D, E, F }, Col); }
		for (int32 I = 0; I < 4; ++I) { const double A = 200 + P() * 880, B = 160 + P() * 400, C = 240 + P() * 160, D = 120 + P() * 120, E = 0.08 + P() * 0.08, F = P() * TAU; Add(Wisps, { A, B, C, D, E, F }, I % 2 ? Rgb(0x7CF2FF) : Rgb(0xF5C451)); }
		for (int32 I = 0; I < 40; ++I) { const double A = P() * W, B = P() * H, C = P() * TAU, D = 0.6 + P() * 1.4; Add(Sparkles8, { A, B, C, D }); }
		for (int32 I = 0; I < 70; ++I) { const double A = P() * W, B = P() * H, C = 0.4 + P(), D = P() * TAU; Add(Dust8, { A, B, C, D }); }
	}
	{ // 9 The Neighbour's Kitchen
		FStream P(29);
		for (int32 I = 0; I < 40; ++I) { const double A = P() * W, B = P() * H, C = 0.4 + P(), D = P() * TAU; Add(Dust9, { A, B, C, D }); }
	}
	{ // 10 The Vet's Waiting Room
		FStream P(29);
		for (int32 I = 0; I < 18; ++I) { const double A = 120 + P() * 300, B = P() * TAU, C = 0.6 + P() * 0.8; Add(Fur, { A, B, C }, P() < 0.5 ? Rgb(0xF7EBDD) : Rgb(0x8E9CA3)); }
	}
	{ // 11 The Pet Food Factory
		FStream P(29);
		for (int32 I = 0; I < 34; ++I) { const double A = P() * (W + 80), B = B1A + 18 + P() * (B1B - B1A - 36), C = P() * TAU, D = P() < 0.5 ? 1.0 : 0.0; Add(Kibble1, { A, B, C, D }); }
		for (int32 I = 0; I < 34; ++I) { const double A = P() * (W + 80), B = B2A + 18 + P() * (B2B - B2A - 36), C = P() * TAU, D = P() < 0.5 ? 1.0 : 0.0; Add(Kibble2, { A, B, C, D }); }
	}
	{ // 12 The Litterbox Dimension
		FStream P(29);
		for (int32 Tries = 0; Tries < 3000 && Twinkles.size() < 46; ++Tries) { const double X = P() * W, Y = P() * H; if (!InBox(X, Y)) { const double C = P() * TAU, D = 0.6 + P() * 1.4; Add(Twinkles, { X, Y, C, D }); } }
		for (int32 I = 0; I < 60; ++I) { const double A = BX + RIMW + 20 + P() * (BW - 2 * RIMW - 40), B = BY + RIMW + 130 + P() * (BH - 2 * RIMW - 130), C = 0.6 + P() * 0.8, D = P(), E = 1.2 + P() * 1.4; Add(Grains, { A, B, C, D, E }); }
		const double Flp[6][3] = { { 18, 130, 14 }, { 1262, 420, 12 }, { 640, 14, 10 }, { 330, 706, 11 }, { 1258, 200, 9 }, { 22, 520, 13 } };
		for (const auto& F : Flp)
		{
			FParticle C;
			C.V[0] = F[0]; C.V[1] = F[1]; C.V[2] = F[2];
			double Pts[8];
			for (double& Q : Pts) Q = 0.75 + P() * 0.35;
			C.V[3] = P() * TAU;
			C.V[4] = P() < 0.5 ? 1.0 : -1.0;
			Clumps.push_back(C);
			// The outline's eight radii, packed after the clump (a second particle, its V[0..7]).
			FParticle R;
			for (int32 Q = 0; Q < 8; ++Q) R.V[Q] = Pts[Q];
			Clumps.push_back(R);
		}
	}
}

int32 FPawAmbient::Count(size_t N) const
{
	return Budget >= 1.0 ? static_cast<int32>(N) : FMath::CeilToInt(static_cast<double>(N) * FMath::Max(Budget, 0.0));
}

void FPawAmbient::Sprite(int32 Id, double X, double Y, double Angle, double SX, double SY, double Order)
{
	const int32 Cell = Cells.IsValidIndex(Id) ? Cells[Id] : INDEX_NONE;
	if (Cell == INDEX_NONE)
	{
		++Missing;
		return;
	}
	const double Size = 2.0 * SpriteDefs[Id].R * At.Scale;
	if (Size * FMath::Abs(SX) < 0.5 || Size * SY < 0.5)
	{
		return;
	}
	FPawSprite S;
	S.Cell = Cell;
	S.X = At.X + X * At.Scale;
	S.Y = At.Y + Y * At.Scale;
	S.Width = Size * FMath::Abs(SX);
	S.Height = Size * SY;
	S.bFlipX = SX < 0.0;
	S.Angle = Angle;
	S.Order = Order;
	Out->AddSprite(EPawLayer::Props, S);
	++Sprites;
}

void FPawAmbient::Draw(int32 Realm, double T, double InBudget, const FPlace& Place, FPawFxCanvas& InLow, FPawFxCanvas& InHigh,
	UPawSpriteRenderer& InOut)
{
	Low = &InLow;
	High = &InHigh;
	Out = &InOut;
	At = Place;
	Budget = FMath::Clamp(InBudget, 0.0, 1.0);
	Sprites = 0;
	Missing = 0;
	const UPawSpriteAtlas* Atlas = InOut.GetAtlas();
	if (Atlas != CellsFor)
	{
		CellsFor = Atlas;
		Cells.Init(INDEX_NONE, SpriteCount);
		for (int32 I = 0; Atlas && I < SpriteCount; ++I)
		{
			Cells[I] = Atlas->Find(SpriteDefs[I].Name);
		}
	}
	const double Time = Budget > 0.0 ? T : 0.0;
	switch (Realm)
	{
	case 1: Backyard(Time); break;
	case 2: Alley(Time); break;
	case 3: Park(Time); break;
	case 4: Rooftops(Time); break;
	case 5: Sewers(Time); break;
	case 6: Rival(Time); break;
	case 7: Portal(Time); break;
	case 8: Mythic(Time); break;
	case 9: Kitchen(Time); break;
	case 10: Vet(Time); break;
	case 11: Factory(Time); break;
	case 12: Litterbox(Time); break;
	default: break;
	}
}

void FPawAmbient::Backyard(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	// live: the sprinkler's spray sweeping.
	if (Budget > 0.0)
	{
		const double A = -0.9 + std::sin(T * 1.1) * 0.75;
		for (int32 K = 0; K < 18; ++K)
		{
			const double D = 18 + K * 11;
			L.Dot(80 + std::cos(A) * D, 476 + std::sin(A) * D * 0.8 - std::sin(K / 17.0 * Pi) * 26, 2.6 - K * 0.08, Rgba(214, 244, 255, 0.85 - K * 0.035));
		}
	}
	// air: dandelion seeds, two butterflies.
	for (int32 I = 0; I < Count(Seeds.size()); ++I)
	{
		const double* S = Seeds[I].V;
		const double X = Wrap(S[0] + T * 16 * S[2], W + 80) - 40, Y = S[1] + std::sin(T * 0.7 + S[3]) * 16;
		L.Dot(X + 9, Y + 14, 3.5, Rgba(30, 60, 20, 0.14));
		for (int32 K = 0; K < 8; ++K) { const double A = K / 8.0 * TAU + T * 0.3; Hi.Line(X, Y, X + std::cos(A) * 5, Y + std::sin(A) * 5, 1, Rgba(255, 255, 255, 0.92)); }
		Hi.Line(X, Y, X - 2, Y + 7, 1, Rgba(120, 100, 70, 0.8));
	}
	for (int32 F = 0; F < static_cast<int32>(Flies.size()); ++F)
	{
		const double Ph = Flies[F].V[0], Bx = 520 + std::sin(T * 0.21 + Ph) * 330, By = 330 + std::sin(T * 0.34 + Ph * 2) * 190;
		const double Flap = 0.25 + 0.75 * std::abs(std::sin(T * 9 + Ph));
		L.Ellipse(Bx + 12, By + 20, 2 + 10 * Flap, 4, 0, Rgba(30, 60, 20, 0.14));
		Sprite(F == 0 ? ButterflyYellow : ButterflyPink, Bx, By, std::sin(T * 0.5 + Ph) * 0.6, Flap, 1, 20);
	}
}

void FPawAmbient::Alley(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	const FLinearColor Pink = Rgb(0xFF3D8B), Cyan = Rgb(0x3DE0FF);
	// live: the neon fish flickering, the window's glow, rings in the puddles, steam from the manhole.
	const double On = std::sin(T * 23) * std::sin(T * 7.3) > 0.9 ? 0.35 : 1.0;
	L.Soft(380, 36, 150, Pink.CopyWithNewOpacity(0.3f * On));
	FPts Fish;
	for (int32 I = 0; I <= 33; ++I) { const double A = TAU * I / 32; Fish.Add(FVector2D(372 + std::cos(A) * 40, 36 + std::sin(A) * 16)); }
	FPts Tail = { FVector2D(412, 36), FVector2D(440, 22), FVector2D(440, 50), FVector2D(412, 36), FVector2D(440, 22) };
	for (const FPts* Part : { &Fish, &Tail })
	{
		L.Stroke(*Part, 5, Pink.CopyWithNewOpacity(0.95f * On));
		L.Stroke(*Part, 1.6, Rgba(255, 230, 240, 0.9 * On));
	}
	L.Soft(845, 698, 90, Cyan.CopyWithNewOpacity(0.25f));
	for (int32 I = 0; I < Count(Drops.size()); ++I)
	{
		const double* D = Drops[I].V;
		const double Age = Wrap(T + D[3], D[2]), U = Age / D[2];
		L.EllipseLine(D[0], D[1], 3 + U * 26, 1.5 + U * 10, 0, 1.3, Rgba(170, 190, 235, 0.55 * (1 - U)));
	}
	for (int32 S = 0; S < (Budget > 0.0 ? 7 : 0); ++S)
	{
		const double A2 = Wrap(T * 0.22 + S / 7.0, 1);
		L.Soft(520 + std::sin(A2 * 6 + S) * 18, 540 - A2 * 170, 14 + A2 * 34, Rgb(0xC9D2E6, 0.3 * (1 - A2)));
	}
	// air: the rain.
	for (int32 I = 0; I < Count(Rain.size()); ++I)
	{
		const double* R = Rain[I].V;
		const double X = Wrap(R[0] - T * 60, W + 100) - 50, Y = Wrap(R[1] + T * 620 * R[2], H + 40) - 20;
		Hi.Line(X, Y, X - 3, Y - 14, 1.2, Rgba(169, 188, 230, 0.3));
	}
}

void FPawAmbient::Park(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	constexpr double PX = 1060, PY = 590, PRX = 180, PRY = 100;
	// live: ripples, koi circling under the pads.
	const double Rip[3][2] = { { 1000, 600 }, { 1110, 610 }, { 1060, 545 } };
	for (int32 R = 0; R < (Budget > 0.0 ? 3 : 0); ++R)
	{
		const double U = Wrap(T * 0.4 + R / 3.0, 1);
		L.EllipseLine(Rip[R][0], Rip[R][1], 4 + U * 30, 2 + U * 14, 0, 1.5, Rgba(255, 255, 255, 0.5 * (1 - U)));
	}
	const double Kois[3][2] = { { 0, 1 }, { 2.4, 0.8 }, { 4.1, 1.15 } };
	for (int32 I = 0; I < 3; ++I)
	{
		const double A = T * 0.35 * Kois[I][1] + Kois[I][0];
		const double X = PX + std::cos(A) * (PRX - 60), Y = PY + std::sin(A) * (PRY - 38);
		const double Dir = std::atan2(std::cos(A) * (PRY - 38), -std::sin(A) * (PRX - 60));
		const FVector2D Sh = FPen::Turn(3, 5, Dir);
		L.Ellipse(X + Sh.X, Y + Sh.Y, 15, 6, Dir, Rgba(20, 70, 100, 0.25));
		Sprite(I == 1 ? KoiWhite : KoiOrange, X, Y, Dir, 1, 1, 10);
	}
	Sprite(ParkPads, PX, PY, 0, 1, 1, 20);
	// air: leaves drifting down, tumbling.
	for (int32 I = 0; I < Count(Fall.size()); ++I)
	{
		const double* F = Fall[I].V;
		const double X = Wrap(F[0] + T * 16 * F[2] + std::sin(T * 0.7 + F[3]) * 34, W + 60) - 30;
		const double Y = Wrap(F[1] + T * 24 * F[2], H + 60) - 30;
		const double Rot = T * 1.2 * F[2] + F[3], Sc = 0.25 + 0.75 * std::abs(std::cos(T * 2.2 * F[2] + F[3]));
		L.Ellipse(X + 10, Y + 14, 5, 2.6, Rot, Rgba(20, 60, 30, 0.15));
		Hi.Ellipse(X, Y, 7 * Sc, 3.6, Rot, Fall[I].Col);
		Hi.EllipseLine(X, Y, 7 * Sc, 3.6, Rot, 1.2, Rgba(40, 80, 40, 0.7));
		const FVector2D Rib = FPen::Turn(6 * Sc, 0, Rot);
		Hi.Line(X - Rib.X, Y - Rib.Y, X + Rib.X, Y + Rib.Y, 1, Rgba(40, 80, 40, 0.6));
	}
}

void FPawAmbient::Rooftops(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	const FLinearColor Win = Rgb(0xFFC35C), Warm = Rgb(0xFF8E6E);
	// live: the string lights, the cars far below (inside the street's corner, under the parapet).
	for (int32 B = 0; B <= 18; ++B)
	{
		const double U = B / 18.0, X = 280 + U * 720, Y = 26 + 4 * U + std::sin(U * Pi) * 46;
		L.Soft(X, Y + 8, 22, (B % 3 == 0 ? Warm : Win).CopyWithNewOpacity(static_cast<float>(0.22 + 0.14 * std::sin(T * 2.2 + B * 1.7))));
	}
	for (const FParticle& C : Cars)
	{
		const double* V = C.V;
		const double X = NX - 40 + Wrap(V[0] + V[1] * T * 46 * V[3], (W - NX) + 80), Y = V[2];
		if (X < NX + 22 || X > W + 20) continue;
		FPts Body; RoundRect(Body, X - 13, Y - 7, 26, 14, 4);
		L.Poly(Body, C.Col); Close(Body); L.Stroke(Body, 1.6, Ink);
		FPts Glass; RoundRect(Glass, X - 6, Y - 5, 12, 10, 2); L.Poly(Glass, Rgba(30, 36, 64, 0.6));
		L.Soft(X + V[1] * 16, Y - 3, 10, Win.CopyWithNewOpacity(0.8f)); L.Soft(X + V[1] * 16, Y + 3, 10, Win.CopyWithNewOpacity(0.8f));
		L.Soft(X - V[1] * 15, Y, 7, Rgb(0xFF4A4A, 0.7));
	}
	// air: cloud shadows, the laundry swinging on its line, chimney smoke, pigeons.
	for (int32 K = 0; K < Count(CloudShadows.size()); ++K)
	{
		const double* Cd = CloudShadows[K].V;
		const double Cx = Wrap(Cd[0] + T * 14 * Cd[2], W + 900) - 450;
		Hi.SoftEllipse(Cx, Cd[1], 300, 165, Rgb(0x1E2850, 0.12));
		Hi.SoftEllipse(Cx + 160, Cd[1] + 22, 200, 110, Rgb(0x1E2850, 0.1));
	}
	const FVector2D Mid = (L0 + L1) * 0.5 + FVector2D(0, 34);
	FPts Rope; Quad(Rope, L0, Mid, L1, 16);
	Hi.Stroke(Rope, 1.6, Ink);
	const int32 Cloth[4] = { ShirtCoral, TowelYellow, ShirtWhite, TowelBlue };
	for (int32 Wn = 0; Wn < 4; ++Wn)
	{
		const double U = 0.2 + Wn * 0.2, V = 1 - U;
		const FVector2D Pt = L0 * (V * V) + Mid * (2 * V * U) + L1 * (U * U);
		Sprite(Cloth[Wn], Pt.X, Pt.Y, std::sin(T * 2 + Wn * 1.3) * 0.18, 1, 1, 10);
	}
	for (int32 I = 0; I < 3; ++I)
	{
		for (int32 S = 0; S < (Budget > 0.0 ? 6 : 0); ++S)
		{
			const double Age = Wrap(T * 0.28 + S / 6.0 + I * 0.13, 1);
			const double Sx = Chimneys[I][0] + Age * 70 + std::sin(Age * 5 + S) * 8, Sy = Chimneys[I][1] - Age * 110, R = 8 + Age * 22;
			Hi.Dot(Sx, Sy, R, Rgb(0xEEF1F8, 0.6 * (1 - Age)));
			Hi.Ring(Sx, Sy, R, 1.2, Rgba(60, 70, 110, 0.25 * (1 - Age)));
		}
	}
	for (int32 B = 0; B < Count(Birds.size()); ++B)
	{
		const double* Bd = Birds[B].V;
		const double Bx = Wrap(Bd[0] + T * 70 * Bd[2], W + 300) - 150, By = Bd[1] + std::sin(T * 0.8 + Bd[3]) * 20, Flap = std::sin(T * 10 + Bd[3]);
		L.Ellipse(Bx + 40, By + 70, 10, 4, 0, Rgba(30, 36, 70, 0.16));
		FPts Wing;
		Quad(Wing, FVector2D(Bx - 16, By - 6 * Flap), FVector2D(Bx - 8, By - 10 * Flap - 2), FVector2D(Bx, By), 6);
		Quad(Wing, FVector2D(Bx, By), FVector2D(Bx + 8, By - 10 * Flap - 2), FVector2D(Bx + 16, By - 6 * Flap), 6);
		Hi.Stroke(Wing, 6, Ink);
		Hi.Stroke(Wing, 3, Rgb(0xA7AEC2));
		Hi.Ellipse(Bx, By + 1, 6, 4, 0, Rgb(0xA7AEC2));
		Hi.EllipseLine(Bx, By + 1, 6, 4, 0, 1.8, Ink);
	}
}

void FPawAmbient::Sewers(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	const FLinearColor Glow = Rgb(0xB6F64A);
	// live: the grate's light, the sludge flowing and bubbling, a drip, the rubber duck.
	L.Soft(780, 300, 120, Glow.CopyWithNewOpacity(static_cast<float>(0.08 + 0.06 * std::sin(T * 2))));
	for (int32 I = 0; I < Count(Streaks.size()); ++I)
	{
		const double* S = Streaks[I].V;
		const double X = Wrap(S[0] + T * 40 * S[2], W + 200) - 100;
		L.Line(X, S[1], X + S[3], S[1], 2, S[4] > 0.5 ? Glow.CopyWithNewOpacity(static_cast<float>(0.35 * S[2])) : Rgb(0x1C4A43, 0.9));
	}
	for (int32 I = 0; I < Count(Bubbles.size()); ++I)
	{
		const double* B = Bubbles[I].V;
		const double U = Wrap(T * 0.45 * B[2] + B[3], 1.25);
		if (U > 1) continue;
		const double X = Wrap(B[0] + T * 32, W);
		L.Dot(X, B[1], 2 + U * 9, Glow.CopyWithNewOpacity(0.22f));
		L.Ring(X, B[1], 2 + U * 9, 1.6, Glow.CopyWithNewOpacity(0.75f));
	}
	if (Budget > 0.0)
	{
		const double A = Wrap(T * 0.8, 1);
		if (A < 0.6) { L.Ellipse(123, 182 + (A / 0.6) * (A / 0.6) * 68, 3.5, 5, 0, Glow); }
		else { const double Ru = (A - 0.6) / 0.4; L.EllipseLine(124, 252, 4 + Ru * 22, 2 + Ru * 8, 0, 2, Glow.CopyWithNewOpacity(static_cast<float>(0.8 * (1 - Ru)))); }
	}
	const double Dx = Wrap(T * 30, W + 120) - 60, Dy = 642 + std::sin(T * 1.7) * 3, Da = std::sin(T * 1.3) * 0.08;
	const FVector2D Sh = FPen::Turn(2, 12, Da);
	L.Ellipse(Dx + Sh.X, Dy + Sh.Y, 20, 5, Da, Rgba(0, 0, 0, 0.25));
	Sprite(Duck, Dx, Dy, Da, 1, 1, 10);
	// air: spores rising.
	for (int32 I = 0; I < Count(Spores.size()); ++I)
	{
		const double* S = Spores[I].V;
		const double X = S[0] + std::sin(T * 0.7 + S[3]) * 12, Y = Wrap(S[1] - T * 12 * S[2], H + 20) - 10;
		Hi.Soft(X, Y, S[4] * 5, Glow.CopyWithNewOpacity(0.18f));
		Hi.Dot(X, Y, S[4], Glow.CopyWithNewOpacity(0.8f));
	}
}

void FPawAmbient::Rival(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	// live: the yarn ball rolling, its thread trailing to the bowl.
	const double X = 520 + std::sin(T * 0.4) * 280, Y = 612;
	FPts Thread; Cubic(Thread, FVector2D(X + 20, Y + 6), FVector2D(X + 80, Y + 30), FVector2D(880, 600), FVector2D(916, 640), 24);
	L.Stroke(Thread, 2, Rgb(0x2EC4B6));
	L.Ellipse(X + 6, Y + 20, 22, 7, 0, Rgba(20, 5, 5, 0.3));
	Sprite(Yarn, X, Y, X / 22, 1, 1, 10);
	// air: dust motes, fur tufts drifting.
	for (int32 I = 0; I < Count(Dust6.size()); ++I)
	{
		const double* D = Dust6[I].V;
		Hi.Dot(Wrap(D[0] + T * 6 * D[2] + std::sin(T * 0.3 + D[3]) * 10, W), Wrap(D[1] + std::cos(T * 0.25 + D[3]) * 12 - T * 2, H), 1.4,
			Rgba(255, 233, 201, 0.25 + 0.25 * std::sin(T + D[3])));
	}
	auto Tuft = [](const FPen& P, double TX, double TY, double A, const FLinearColor& Col)
	{
		for (int32 I = 0; I < 4; ++I)
		{
			FPts Pts;
			const FVector2D Q = FPen::Turn(6 + I * 2, -6 + I * 3, A), E = FPen::Turn(14 + I * 2, -2 + I * 4, A);
			Quad(Pts, FVector2D(TX, TY), FVector2D(TX + Q.X, TY + Q.Y), FVector2D(TX + E.X, TY + E.Y), 6);
			P.Stroke(Pts, 2, Col);
		}
	};
	for (int32 K = 0; K < Count(Tufts.size()); ++K)
	{
		const double* F = Tufts[K].V;
		const double Fx = Wrap(F[0] + T * 12 * F[2], W + 40) - 20, Fy = F[1] + std::sin(T * 0.5 + F[3]) * 20, Fa = F[3] + std::sin(T * 0.7 + F[3]) * 0.8;
		Tuft(L, Fx + 8, Fy + 12, Fa, Rgba(40, 10, 10, 0.25));
		Tuft(Hi, Fx, Fy, Fa, Rgb(0xEFE6DA));
	}
}

void FPawAmbient::Portal(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	const FLinearColor Dark = Rgb(0xA65B34, 0.55), Light = Rgb(0xC98157, 0.55), Cyan = Rgb(0x3DF2E0), Violet = Rgb(0x7B5CFF);
	// live: the floor's checker twisted into a spiral, each ring turning its own way, very slowly; the spiral line.
	for (int32 K = 0; K < 16; ++K)
	{
		const double R0 = K * 70.0, R1 = R0 + 70.0, Off = T * 0.05 * (K % 2 ? 1 : -1) + K * 0.13;
		for (int32 S = 0; S < 24; S += 2)
		{
			const double A0 = Off + S / 24.0 * TAU, Step = (TAU / 24.0) / 4.0;
			for (int32 Q = 0; Q < 4; ++Q)
			{
				const double A = A0 + Q * Step, B = A + Step;
				FPts Cell = { FVector2D(PCX + std::cos(A) * R0, PCY + std::sin(A) * R0), FVector2D(PCX + std::cos(A) * R1, PCY + std::sin(A) * R1),
					FVector2D(PCX + std::cos(B) * R1, PCY + std::sin(B) * R1), FVector2D(PCX + std::cos(B) * R0, PCY + std::sin(B) * R0) };
				L.Poly(Cell, Dark);
			}
		}
	}
	FPts Spiral;
	const double Turn = T * 0.08;
	for (int32 U = 0; U < 800; ++U)
	{
		const double Th = U * 0.045, R = 6 * std::exp(0.16 * Th);
		if (R > 1500) break;
		Spiral.Add(FVector2D(PCX + std::cos(Th + Turn) * R, PCY + std::sin(Th + Turn) * R));
	}
	L.Stroke(Spiral, 16, Light);
	for (const auto& Pp : Portals) L.Soft(Pp[0], Pp[1], Pp[2] + 46, Cyan.CopyWithNewOpacity(0.32f));
	// The holes over it (the drawing is a hole of 86: scaled to each portal's).
	for (const auto& Pp : Portals) Sprite(PortalHole, Pp[0], Pp[1], 0, Pp[2] / 86.0, Pp[2] / 86.0, 10);
	// air: the rims pulsing, sparks, what falls through from one hole to another.
	for (int32 I = 0; I < 4; ++I)
	{
		const double* Pp = Portals[I];
		for (int32 R = 0; R < (Budget > 0.0 ? 3 : 0); ++R)
		{
			const double U = Wrap(T * 0.5 + R / 3.0 + I * 0.2, 1);
			Hi.Ring(Pp[0], Pp[1], Pp[2] + 6 + U * 34, 3, (R % 2 ? Violet : Cyan).CopyWithNewOpacity(static_cast<float>(0.7 * (1 - U))));
		}
		Hi.Ring(Pp[0], Pp[1], Pp[2] + 2, 4, FLinearColor::White);
		Hi.Ring(Pp[0], Pp[1], Pp[2] + 6, 3, Cyan);
	}
	for (int32 S = 0; S < Count(Sparks7.size()); ++S)
	{
		const double* Sp = Sparks7[S].V;
		const double Tw = std::pow(FMath::Max(0.0, std::sin(T * Sp[3] * 2 + Sp[2])), 3.0);
		if (Tw > 0.05) Hi.Star(Sp[0], Sp[1], 6 * Tw + 1, FLinearColor(1.0f, 1.0f, 1.0f, static_cast<float>(0.9 * Tw)));
	}
	struct FTrip { int32 From, To; double Period, Phase; int32 What; };
	const FTrip Trips[5] = { { 0, 1, 9, 0.0, Sock }, { 1, 3, 11, 0.3, Fish }, { 2, 0, 8, 0.6, Clock }, { 3, 2, 10, 0.15, Duck }, { 1, 2, 7, 0.8, Cup } };
	for (int32 J = 0; J < 5; ++J)
	{
		const FTrip& Tr = Trips[J];
		const double K = Wrap(T / Tr.Period + Tr.Phase, 1);
		const double* A = Portals[Tr.From];
		const double* B = Portals[Tr.To];
		const double Mx = (A[0] + B[0]) / 2, My = (A[1] + B[1]) / 2, Qx = Mx + (PCX - Mx) * 0.5, Qy = My + (PCY - My) * 0.5, U = 1 - K;
		const double X = U * U * A[0] + 2 * U * K * Qx + K * K * B[0], Y = U * U * A[1] + 2 * U * K * Qy + K * K * B[1];
		const double Sc = K < 0.15 ? K / 0.15 : (K > 0.85 ? (1 - K) / 0.15 : 1);
		if (Sc <= 0.02) continue;
		const double Ang = T * 1.1 + J * 1.7;
		L.Ellipse(X + 14 * Sc, Y + 24 * Sc, 20 * Sc, 7 * Sc, 0, Rgba(90, 30, 10, 0.2));
		Sprite(Tr.What, X, Y, Ang, Sc, Sc, 20);
		if (Tr.What == Clock)
		{
			const FVector2D Hand1 = FPen::Turn(std::cos(T * 3) * 13 * Sc, std::sin(T * 3) * 13 * Sc, Ang), Hand2 = FPen::Turn(std::cos(T * 0.4) * 8 * Sc, std::sin(T * 0.4) * 8 * Sc, Ang);
			Hi.Line(X, Y, X + Hand1.X, Y + Hand1.Y, 2 * Sc, Ink);
			Hi.Line(X, Y, X + Hand2.X, Y + Hand2.Y, 2.6 * Sc, Ink);
		}
	}
}

void FPawAmbient::Mythic(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	// live: the dust clouds drifting and turning, each at its own depth.
	for (int32 I = 0; I < static_cast<int32>(Clouds.size()); ++I)
	{
		const double* C = Clouds[I].V;
		const double Cx = C[0] + std::cos(T * C[3] + C[4]) * C[2], Cy = C[1] + std::sin(T * C[3] * 0.8 + C[4]) * C[2] * 0.6, Rot = T * C[3] * 0.6 + C[4];
		for (int32 P = 0; P < 5; ++P)
		{
			const double* Pf = &CloudPuffs[(I * 5 + P) * 3];
			const FVector2D O = FPen::Turn(Pf[0], Pf[1], Rot);
			L.Soft(Cx + O.X, Cy + O.Y, Pf[2], Clouds[I].Col.CopyWithNewOpacity(static_cast<float>(C[5])));
		}
	}
	// air: fine dust, currents of motes, wisps of light with trails, sparkles.
	for (int32 D = 0; D < Count(Dust8.size()); ++D)
	{
		const double* Du = Dust8[D].V;
		Hi.Dot(Wrap(Du[0] + T * 5 * Du[2] + std::sin(T * 0.3 + Du[3]) * 14, W), Wrap(Du[1] - T * 4 * Du[2], H), 1.1, Rgba(205, 184, 255, 0.25 + 0.2 * std::sin(T * 0.7 + Du[3])));
	}
	auto StreamY = [](int32 S, double X, double Tm)
	{
		const double Base[3] = { 200, 380, 560 };
		return Base[S] + std::sin(X * 0.006 + Tm * 0.25 + S * 2.1) * 60 + std::sin(X * 0.013 - Tm * 0.17 + S) * 26;
	};
	for (int32 M = 0; M < Count(Motes.size()); ++M)
	{
		const double* Mo = Motes[M].V;
		const double X = Wrap(Mo[0] + T * Mo[3], W + 80) - 40, Y = StreamY(static_cast<int32>(Mo[1]), X, T) + Mo[2] + std::sin(T * 0.9 + Mo[4]) * 6;
		const double Tw = 0.55 + 0.45 * std::sin(T * 1.6 + Mo[4]);
		Hi.Dot(X, Y, Mo[5] * 3.2, Motes[M].Col.CopyWithNewOpacity(static_cast<float>(0.18 * Tw)));
		Hi.Dot(X, Y, Mo[5], Motes[M].Col.CopyWithNewOpacity(static_cast<float>(0.9 * Tw)));
	}
	for (int32 Wn = 0; Wn < Count(Wisps.size()); ++Wn)
	{
		const double* Ws = Wisps[Wn].V;
		auto At2 = [Ws](double Tm) { return FVector2D(Ws[0] + std::sin(Tm * Ws[4] + Ws[5]) * Ws[2], Ws[1] + std::sin(Tm * Ws[4] * 1.7 + Ws[5] * 2) * Ws[3]); };
		for (int32 K = 14; K >= 0; --K)
		{
			const FVector2D Pt = At2(T - K * 0.12);
			const double F = 1.0 - K / 15.0;
			Hi.Dot(Pt.X, Pt.Y, 2 + 5 * F, Wisps[Wn].Col.CopyWithNewOpacity(static_cast<float>(0.08 + 0.3 * F * F)));
		}
		const FVector2D Hd = At2(T);
		Hi.Soft(Hd.X, Hd.Y, 34, Wisps[Wn].Col.CopyWithNewOpacity(0.4f));
		Hi.Dot(Hd.X, Hd.Y, 3, FLinearColor(1.0f, 1.0f, 1.0f, 0.9f));
	}
	for (int32 S = 0; S < Count(Sparkles8.size()); ++S)
	{
		const double* Sp = Sparkles8[S].V;
		const double Tw = std::pow(FMath::Max(0.0, std::sin(T * Sp[3] + Sp[2])), 3.0);
		if (Tw > 0.05) Hi.Star(Sp[0], Sp[1], 7 * Tw + 1, (S % 3 == 0 ? Rgb(0xF5C451) : FLinearColor::White).CopyWithNewOpacity(static_cast<float>(0.9 * Tw)));
	}
}

void FPawAmbient::Kitchen(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	const FLinearColor Pea = Rgb(0x8CC63F);
	// live: a pea rolling.
	const double X = 430 + std::sin(T * 0.7) * 140, Y = 300;
	L.Ellipse(X + 2, Y + 6, 6, 2.5, 0, Rgba(140, 90, 0, 0.22));
	L.Dot(X, Y, 5.5, Pea);
	L.Ring(X, Y, 5.5, 1.6, Ink);
	L.Dot(X - 2 + std::cos(T * 4), Y - 2, 1.5, Rgba(255, 255, 255, 0.7));
	// air: steam from the pot, flour dust, a fly, the tap dripping.
	for (int32 I = 0; I < (Budget > 0.0 ? 9 : 0); ++I)
	{
		const double A = Wrap(T * 0.25 + I / 9.0, 1), Sx = 482 + A * 60 + std::sin(A * 7 + I) * 12, Sy = 40 + A * 90, R = 12 + A * 40;
		Hi.Dot(Sx, Sy, R, Rgba(255, 255, 255, 0.55 * (1 - A)));
		Hi.Ring(Sx, Sy, R, 1.2, Rgba(200, 170, 90, 0.3 * (1 - A)));
	}
	for (int32 D = 0; D < Count(Dust9.size()); ++D)
	{
		const double* Du = Dust9[D].V;
		Hi.Dot(Wrap(Du[0] + std::sin(T * 0.3 + Du[3]) * 20 + T * 4 * Du[2], W), Wrap(Du[1] - T * 3 * Du[2], H), 1.6, Rgba(255, 255, 255, 0.35 + 0.3 * std::sin(T * 0.8 + Du[3])));
	}
	if (Budget > 0.0)
	{
		const double Fx = 760 + std::sin(T * 1.3) * 120 + std::sin(T * 5.1) * 18, Fy = 300 + std::sin(T * 1.7) * 80 + std::cos(T * 6.3) * 14;
		L.Dot(Fx + 10, Fy + 16, 3, Rgba(140, 90, 0, 0.2));
		const double Wf = 0.5 + 0.5 * std::abs(std::sin(T * 40));
		Hi.Ellipse(Fx - 4, Fy - 4, 5 * Wf, 3, -0.6, Rgba(220, 235, 255, 0.8)); Hi.EllipseLine(Fx - 4, Fy - 4, 5 * Wf, 3, -0.6, 1, Ink);
		Hi.Ellipse(Fx + 4, Fy - 4, 5 * Wf, 3, 0.6, Rgba(220, 235, 255, 0.8)); Hi.EllipseLine(Fx + 4, Fy - 4, 5 * Wf, 3, 0.6, 1, Ink);
		Hi.Dot(Fx, Fy, 3.5, Ink);
		const double Dd = Wrap(T * 0.9, 1);
		if (Dd < 0.7) { Hi.Ellipse(840, 16 + Dd / 0.7 * 24, 2.4, 3.2, 0, Rgb(0xBDE6FF)); Hi.EllipseLine(840, 16 + Dd / 0.7 * 24, 2.4, 3.2, 0, 1, Ink); }
	}
}

void FPawAmbient::Vet(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	constexpr double FX = 560, FY = 340;
	// air: the ceiling fan's shadow turning over everything; pet hair drifting round in its draft.
	const double Spin = T * 0.6;
	for (int32 B = 0; B < 4; ++B)
	{
		const double A = Spin + B / 4.0 * TAU;
		const FVector2D C = FPen::Turn(150, 0, A);
		Hi.Ellipse(FX + C.X, FY + C.Y, 130, 26, A, Rgba(20, 70, 62, 0.09));
	}
	Hi.Dot(FX, FY, 26, Rgba(20, 70, 62, 0.09));
	for (int32 I = 0; I < Count(Fur.size()); ++I)
	{
		const double* F = Fur[I].V;
		const double An = F[1] + T * 0.18 * F[2], Rad = F[0] + std::sin(T * 0.5 + F[1]) * 20;
		const double X = FX + std::cos(An) * Rad * 1.4, Y = FY + std::sin(An) * Rad * 0.9, Rot = An + Pi / 2;
		for (int32 S = 0; S < 3; ++S)
		{
			const FVector2D Q = FPen::Turn(5 + S * 2, -5 + S * 3, Rot), E = FPen::Turn(12 + S * 2, -1 + S * 3, Rot);
			FPts Shadow, Hair;
			Quad(Shadow, FVector2D(X + 6, Y + 10), FVector2D(X + 6 + Q.X, Y + 10 + Q.Y), FVector2D(X + 6 + E.X, Y + 10 + E.Y), 5);
			Quad(Hair, FVector2D(X, Y), FVector2D(X + Q.X, Y + Q.Y), FVector2D(X + E.X, Y + E.Y), 5);
			L.Stroke(Shadow, 2, Rgba(30, 80, 70, 0.2));
			Hi.Stroke(Hair, 2, Fur[I].Col);
		}
	}
}

void FPawAmbient::Factory(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	const FLinearColor Beacon = Rgb(0xFF7A1A), Slat = Rgb(0x3A373D);
	constexpr double Sp = 60;
	// live: the belts running (their slats, the kibble on them), the beacons sweeping.
	const double O1 = Wrap(-T * Sp, 28), O2 = Wrap(T * Sp, 28);
	for (double X = -28; X < W + 28; X += 28)
	{
		L.Line(X + O1, B1A + 4, X + O1, B1B - 4, 2, Slat);
		L.Line(X + O2, B2A + 4, X + O2, B2B - 4, 2, Slat);
	}
	for (const FParticle& K : Kibble1) Sprite(K.V[3] > 0.5 ? KibbleBone : KibbleRound, Wrap(K.V[0] - T * Sp, W + 80) - 40, K.V[1], K.V[2], 1, 1, 5);
	for (const FParticle& K : Kibble2) Sprite(K.V[3] > 0.5 ? KibbleBone : KibbleRound, Wrap(K.V[0] + T * Sp, W + 80) - 40, K.V[1], K.V[2], 1, 1, 5);
	const double Beacons[2][2] = { { 1000, 178 }, { 250, 548 } };
	for (int32 B = 0; B < 2; ++B)
	{
		const double Ang = T * 2.2 + B * 2;
		FPts Pts;
		TArray<FLinearColor, TInlineAllocator<96>> Cols;
		Pts.Add(L.P(Beacons[B][0], Beacons[B][1])); Cols.Add(Beacon.CopyWithNewOpacity(0.38f));
		for (int32 I = 0; I <= 12; ++I)
		{
			const double A = Ang - 0.28 + 0.56 * I / 12;
			Pts.Add(L.P(Beacons[B][0] + std::cos(A) * 240, Beacons[B][1] + std::sin(A) * 240));
			Cols.Add(Beacon.CopyWithNewOpacity(0.0f));
		}
		Low->Polygon(Pts, Cols);
	}
	Sprite(Hopper, 1160, 33, 0, 1, 1, 30);
	// air: kibble falling from the chute, the vents' steam, the beacons' domes lit.
	for (int32 F = 0; F < (Budget > 0.0 ? 5 : 0); ++F)
	{
		const double U = Wrap(T * 1.2 + F / 5.0, 1);
		Sprite(F % 2 == 0 ? KibbleBone : KibbleRound, 1120 + std::sin(F * 3.0) * 6, 80 + U * 22, T * 3 + F, 1, 1, 25);
	}
	const double Vents[2][2] = { { 190, 330 }, { 830, 420 } };
	for (int32 V = 0; V < 2; ++V)
	{
		for (int32 K = 0; K < (Budget > 0.0 ? 6 : 0); ++K)
		{
			const double A = Wrap(T * 0.35 + K / 6.0 + V * 0.3, 1);
			Hi.Dot(Vents[V][0] + std::sin(A * 6 + K) * 14 + A * 20, Vents[V][1] - A * 120, 10 + A * 30, Rgb(0xE8E2DA, 0.5 * (1 - A)));
		}
	}
	for (int32 B = 0; B < 2; ++B) Hi.Soft(Beacons[B][0], Beacons[B][1], 26, Beacon.CopyWithNewOpacity(static_cast<float>(0.45 + 0.3 * std::sin(T * 6 + B))));
}

void FPawAmbient::Litterbox(double T)
{
	const FPen L{ Low, At.Scale, At.X, At.Y }, Hi{ High, At.Scale, At.X, At.Y };
	// live: stars twinkling in the void, the rim's colours travelling round.
	for (int32 I = 0; I < Count(Twinkles.size()); ++I)
	{
		const double* S = Twinkles[I].V;
		const double Tw = std::pow(FMath::Max(0.0, std::sin(T * S[3] + S[2])), 3.0);
		if (Tw > 0.05) L.Star(S[0], S[1], 5 * Tw + 1, FLinearColor(1.0f, 1.0f, 1.0f, static_cast<float>(0.9 * Tw)));
	}
	FPts Outer, Inner;
	RoundRect(Outer, BX, BY, BW, BH, BR);
	RoundRect(Inner, BX + RIMW, BY + RIMW, BW - 2 * RIMW, BH - 2 * RIMW, BR - RIMW);
	const double Ang = T * 0.25;
	const FVector2D G0(W / 2 + std::cos(Ang) * 700, H / 2 + std::sin(Ang) * 400), G1(W / 2 - std::cos(Ang) * 700, H / 2 - std::sin(Ang) * 400);
	const FLinearColor Stop[3] = { Rgb(0xFF4FBF), Rgb(0xB36BFF), Rgb(0x3FE0D0) };
	auto Grad = [&](const FVector2D& P)
	{
		const FVector2D D = G1 - G0;
		const double U = FMath::Clamp(FVector2D::DotProduct(P - G0, D) / D.SizeSquared(), 0.0, 1.0);
		return U < 0.5 ? Lerp(Stop[0], Stop[1], U * 2) : Lerp(Stop[1], Stop[2], U * 2 - 1);
	};
	const int32 N = Outer.Num();
	for (int32 I = 0; I < N; ++I)
	{
		const int32 J = (I + 1) % N;
		FPts Quad4 = { L.P(Outer[I].X, Outer[I].Y), L.P(Outer[J].X, Outer[J].Y), L.P(Inner[J].X, Inner[J].Y), L.P(Inner[I].X, Inner[I].Y) };
		const FLinearColor Cols[4] = { Grad(Outer[I]), Grad(Outer[J]), Grad(Inner[J]), Grad(Inner[I]) };
		Low->Polygon(Quad4, Cols);
	}
	Close(Outer); Close(Inner);
	L.Stroke(Outer, 3, Ink);
	L.Stroke(Inner, 3, Ink);
	FPts Shine; RoundRect(Shine, BX + 9, BY + 9, BW - 18, BH - 18, BR - 9); Close(Shine);
	L.Stroke(Shine, 3, Rgba(255, 255, 255, 0.35));
	// The scoop and the planet over the rim (the scoop's centre is 100 along its handle from where the concept put its head).
	Sprite(Scoop, 1060 + 100 * std::cos(-0.55), 570 + 100 * std::sin(-0.55), 0, 1, 1, 10);
	Sprite(Planet, 1226, 680, 0, 1, 1, 10);
	// air: grains of sand floating up, clumps drifting in the void.
	for (int32 I = 0; I < Count(Grains.size()); ++I)
	{
		const double* G = Grains[I].V;
		const double Cyc = Wrap(T * 0.04 * G[2] + G[3], 1), X = G[0] + std::sin(T * 0.6 + G[3] * 7) * 6, Y = G[1] - Cyc * 120, A = std::sin(Cyc * Pi);
		L.Dot(X + 4, G[1] + 6, 2 * (1 - Cyc) + 0.5, Rgba(60, 40, 10, 0.18 * A));
		Hi.Dot(X, Y, G[4], Rgb(0xDDC89D, 0.9 * A));
		Hi.Ring(X, Y, G[4], 0.8, Rgba(120, 90, 40, 0.6 * A));
	}
	for (size_t K = 0; K + 1 < Clumps.size(); K += 2)
	{
		const double* F = Clumps[K].V;
		const double* Radii = Clumps[K + 1].V;
		const double Fx = F[0] + std::sin(T * 0.3 + F[3]) * 10, Fy = F[1] + std::sin(T * 0.7 + F[3]) * 8, Rot = T * 0.2 * F[4] + F[3];
		FPts Pts;
		for (int32 Q = 0; Q < 8; ++Q) { const double A = Q / 8.0 * TAU + Rot; Pts.Add(FVector2D(Fx + std::cos(A) * F[2] * Radii[Q], Fy + std::sin(A) * F[2] * Radii[Q])); }
		Hi.Poly(Pts, Rgb(0xBFA77A));
		Close(Pts);
		Hi.Stroke(Pts, 2, Ink);
		const FVector2D O = FPen::Turn(F[2] * 0.2, F[2] * 0.2, Rot);
		Hi.Dot(Fx + O.X, Fy + O.Y, F[2] * 0.35, Rgb(0x9E8858));
	}
}
