#ifndef GODZILLA_CITY_ENGINE_H
#define GODZILLA_CITY_ENGINE_H

#include <cstdint>
#include <random>
#include <vector>


namespace godzillac {

enum class Tile : uint8_t {
	kRoad,
	kPavement,
	kGrass,
	kTree,
	kBuilding,
	kRubble
};


struct Cell {
	Tile tile = Tile::kRoad;
	int32_t building = -1;
	int32_t shade = 0;
};


struct Building {
	int32_t x = 0;
	int32_t y = 0;
	int32_t width = 0;
	int32_t height = 0;
	int32_t capacity = 0;
	int32_t remaining = 0;
	int32_t shade = 0;
	bool destroyed = false;
};


struct Monster {
	double x = 0.0;
	double y = 0.0;
	double heading = 0.0;
	double speed = 0.0;
	double walkPhase = 0.0;
	double breathTimer = 0.0;
	double attackTimer = 0.0;
	double turnTimer = 0.0;
	double targetX = -1.0;
	double targetY = -1.0;
};


struct Fire {
	double x = 0.0;
	double y = 0.0;
	double age = 0.0;
	double lifetime = 4.0;
	double spreadTimer = 1.0;
};


struct Smoke {
	double x = 0.0;
	double y = 0.0;
	double age = 0.0;
	double lifetime = 3.0;
	double size = 0.5;
	double driftX = 0.0;
	double driftY = 0.0;
};


struct Explosion {
	double x = 0.0;
	double y = 0.0;
	double age = 0.0;
	double lifetime = 0.6;
	double radius = 2.0;
};


struct Tank {
	double x = 0.0;
	double y = 0.0;
	double heading = 0.0;
	double turret = 0.0;
	double fireTimer = 2.0;
	double speed = 1.5;
	bool horizontal = true;
	int32_t direction = 1;
};


struct Jet {
	double x = 0.0;
	double y = 0.0;
	double vx = 0.0;
	double vy = 0.0;
	double heading = 0.0;
	double age = 0.0;
	double fireTimer = 0.0;
};


struct Shell {
	double x = 0.0;
	double y = 0.0;
	double vx = 0.0;
	double vy = 0.0;
	double age = 0.0;
	double lifetime = 1.4;
	bool missile = false;
};


struct Car {
	double x = 0.0;
	double y = 0.0;
	double speed = 3.0;
	int32_t shade = 0;
	bool horizontal = true;
	int32_t direction = 1;
};


struct Settings {
	int32_t speed = 5;
	int32_t fire = 7;
	int32_t density = 7;
	int32_t pixelSize = 10;
	bool night = true;
	bool military = true;
	bool traffic = true;
};


class Engine {
public:
	explicit Engine(uint32_t seed = 1);

	void Generate(int32_t columns, int32_t rows, const Settings& settings,
		uint32_t seed);
	void SetSettings(const Settings& settings);
	void Update(double deltaSeconds);

	int32_t Columns() const;
	int32_t Rows() const;
	int32_t BlockWidth() const;
	int32_t BlockHeight() const;
	int32_t RoadWidth() const;
	int32_t RoadHeight() const;

	bool IsInside(int32_t x, int32_t y) const;
	const Cell& CellAt(int32_t x, int32_t y) const;

	const std::vector<Building>& Buildings() const;
	const Monster& MonsterState() const;
	const std::vector<Fire>& Fires() const;
	const std::vector<Smoke>& SmokeParticles() const;
	const std::vector<Explosion>& Explosions() const;
	const std::vector<Tank>& Tanks() const;
	const std::vector<Jet>& Jets() const;
	const std::vector<Shell>& Shells() const;
	const std::vector<Car>& Cars() const;
	const Settings& CurrentSettings() const;

	double ElapsedTime() const;
	int32_t BuildingCount() const;
	int32_t DestroyedBuildings() const;
	int32_t RubbleCount() const;

private:
	void _Clear();
	void _BuildCity(uint32_t seed);
	void _BuildBlock(int32_t left, int32_t top, int32_t right, int32_t bottom);
	void _AddBuilding(int32_t left, int32_t top, int32_t right, int32_t bottom);
	void _PlaceMonster();
	void _PlaceInitialActors();
	void _SpawnCar();
	void _SpawnTank();
	void _SpawnJet();
	void _ChooseTankLane(Tank& tank);
	void _ChooseMonsterTarget();
	void _UpdateMonster(double delta);
	void _ApplyBreath(double delta);
	void _StartBreath();
	void _UpdateFires(double delta);
	void _UpdateTanks(double delta);
	void _UpdateJets(double delta);
	void _UpdateCars(double delta);
	void _UpdateShells(double delta);
	void _UpdateParticles(double delta);
	void _DestroyBuildingsAt(double x, double y, double radius);
	void _SmashArea(double x, double y, double radius, bool explosive);
	bool _SmashCell(int32_t x, int32_t y, bool explosive);
	void _SpawnFire(int32_t x, int32_t y, double chanceScale);
	void _SpawnSmoke(double x, double y, double size, double driftX,
		double driftY);
	void _SpawnExplosion(double x, double y, double radius);
	void _RespawnCar(Car& car);
	double _Random(double minimum, double maximum);
	int32_t _RandomInt(int32_t minimum, int32_t maximum);
	bool _Chance(double probability);
	double _MonsterSpeed() const;

	std::mt19937 fRandomEngine;
	std::vector<Cell> fCells;
	std::vector<Building> fBuildings;
	std::vector<Fire> fFires;
	std::vector<Smoke> fSmoke;
	std::vector<Explosion> fExplosions;
	std::vector<Tank> fTanks;
	std::vector<Jet> fJets;
	std::vector<Shell> fShells;
	std::vector<Car> fCars;
	Settings fSettings;
	Monster fMonster;

	int32_t fColumns = 0;
	int32_t fRows = 0;
	int32_t fBlockWidth = 12;
	int32_t fBlockHeight = 12;
	int32_t fRoadWidth = 2;
	int32_t fRoadHeight = 2;
	int32_t fDestroyedBuildings = 0;
	int32_t fRubbleCount = 0;
	double fTime = 0.0;
	double fBreathTick = 0.0;
	double fTankSpawnTimer = 0.0;
	double fJetSpawnTimer = 0.0;
};


}


#endif
