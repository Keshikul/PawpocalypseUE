#pragma once

#include "CoreMinimal.h"

#include <string>
#include <vector>

class FPawFxCanvas;
class UPawSpriteRenderer;

// The realms' moving parts (2026-11-27). The designer's realm concepts (https://claude.ai/artifact/PecQKwecfTriwB18yZBcyf;
// "The realms look great. I love the animations and the movement. Can you change the game to look like those?") are
// drawing code: tools/art/realms draws each realm's still parts into its floor picture (T_backdrop_<tier>) and the
// drawings that move into the field atlas (amb_*); this is the rest, the concepts' moving layers ported line by line:
//   Low   on the floor, under every sprite (UPawSpriteRenderer's Backdrop band): what moves on the ground or under a prop,
//         and the shadows of what floats;
//   High  over the props, under the creatures' shadows (the Ground band, before the effects): what floats;
//   the drawings as Props sprites (over Low, under High).
// Units are the concept's (a 1280 x 720 screen); FPlace maps them onto the field. Every motion is a function of the time
// alone (no state carried between frames), so a frame is the same however it was reached.
class PAWPOCALYPSE_API FPawAmbient
{
public:
	FPawAmbient();

	// Where the realm's picture lies: field px = (X, Y) + concept units * Scale (UPawSpriteRenderer::AddFloorPicture's
	// placement of the 1920 x 1080 picture, times its 1.5 px per concept unit).
	struct FPlace
	{
		double Scale = 1.5;
		double X = 0.0;
		double Y = 0.0;
	};
	static constexpr double ConceptW = 1280.0;
	static constexpr double ConceptH = 720.0;
	static constexpr double PictureW = 1920.0;
	static constexpr double PictureH = 1080.0;

	// "tier_N" -> N (1..12); 0 for anything else (no moving parts).
	static int32 RealmOf(const std::string& TierId);

	// Realm N's moving parts at T seconds. Budget is the effects setting (UPawSettingsSubsystem::EffectBudget: 0, 0.35, 0.7,
	// 1): it thins the particles; at 0 nothing moves (T is held at 0) and only the scenery is drawn (the rim, the spiral,
	// the drawings), never a particle.
	void Draw(int32 Realm, double T, double Budget, const FPlace& Place, FPawFxCanvas& Low, FPawFxCanvas& High,
		UPawSpriteRenderer& Out);

	// The last Draw: the drawings it added, and how many it could not find in the atlas.
	int32 SpritesDrawn() const { return Sprites; }
	int32 MissingCells() const { return Missing; }
	// Every drawing the realms use (the tests: each is in the field atlas) and its half-size in concept units.
	static TArray<TPair<FString, double>> SpriteTable();

	// The concepts' random stream (mulberry32; tools/art/realms/kit.js rng): the particles are laid out with it, as there.
	struct FStream
	{
		uint32 A;
		explicit FStream(uint32 Seed) : A(Seed) {}
		double operator()();
	};

private:
	struct FParticle
	{
		double V[8] = {};
		FLinearColor Col = FLinearColor::White;
	};
	using FList = std::vector<FParticle>;

	// Realm 1-12's lists (the concepts' rng(29) streams, in their order).
	FList Seeds, Flies, Drops, Rain, Fall, Cars, CloudShadows, Birds, Streaks, Bubbles, Spores, Tufts, Dust6, Sparks7, Clouds,
		Motes, Wisps, Sparkles8, Dust8, Dust9, Fur, Kibble1, Kibble2, Twinkles, Grains, Clumps;
	std::vector<double> CloudPuffs; // Clouds' puffs: 5 x (dx, dy, r) each

	// The frame being drawn.
	FPawFxCanvas* Low = nullptr;
	FPawFxCanvas* High = nullptr;
	UPawSpriteRenderer* Out = nullptr;
	FPlace At;
	double Budget = 1.0;
	int32 Sprites = 0;
	int32 Missing = 0;
	const void* CellsFor = nullptr; // the atlas the cells below were found in
	TArray<int32> Cells;

	int32 Count(size_t N) const;
	void Sprite(int32 Id, double X, double Y, double Angle, double SX, double SY, double Order);

	void Backyard(double T);
	void Alley(double T);
	void Park(double T);
	void Rooftops(double T);
	void Sewers(double T);
	void Rival(double T);
	void Portal(double T);
	void Mythic(double T);
	void Kitchen(double T);
	void Vet(double T);
	void Factory(double T);
	void Litterbox(double T);
};
