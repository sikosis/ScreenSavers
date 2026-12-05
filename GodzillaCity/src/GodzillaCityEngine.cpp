#include "GodzillaCityEngine.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>


namespace {

const int32_t kMaximumColumns = 320;
const int32_t kMaximumRows = 200;
const std::size_t kMaximumFires = 220;
const std::size_t kMaximumSmoke = 140;
const std::size_t kMaximumExplosions = 80;
const std::size_t kMaximumShells = 24;
const std::size_t kMaximumCars = 10;
const std::size_t kMaximumTanks = 3;
const std::size_t kMaximumJets = 2;
const double kPi = 3.14159265358979323846;

}


namespace godzillac {


Engine::Engine(uint32_t seed)
	:
	fRandomEngine(seed)
{
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::Generate(int32_t columns, int32_t rows, const Settings& settings,
	uint32_t seed)
{
	_Clear();
	SetSettings(settings);

	fColumns = std::clamp(columns, 32, kMaximumColumns);
	fRows = std::clamp(rows, 24, kMaximumRows);
	fBlockWidth = std::clamp(fColumns / 9, 10, 22);
	fBlockHeight = std::clamp(fRows / 6, 10, 22);
	fRoadWidth = fBlockWidth >= 15 ? 3 : 2;
	fRoadHeight = fBlockHeight >= 15 ? 3 : 2;

	fRandomEngine.seed(seed);
	fCells.assign(static_cast<std::size_t>(fColumns) * fRows, Cell());

	_BuildCity(seed);
	_PlaceMonster();
	_PlaceInitialActors();
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::SetSettings(const Settings& settings)
{
	const bool militaryWasEnabled = fSettings.military;
	const bool trafficWasEnabled = fSettings.traffic;

	fSettings = settings;
	fSettings.speed = std::clamp(fSettings.speed, 1, 10);
	fSettings.fire = std::clamp(fSettings.fire, 0, 10);
	fSettings.density = std::clamp(fSettings.density, 1, 10);
	fSettings.pixelSize = std::clamp(fSettings.pixelSize, 4, 32);

	if (!fSettings.military) {
		fTanks.clear();
		fJets.clear();
		fShells.clear();
	} else if (!militaryWasEnabled && fColumns > 0) {
		fTankSpawnTimer = fTime + 1.0;
		fJetSpawnTimer = fTime + 1.0;
	}

	if (!fSettings.traffic) {
		fCars.clear();
	} else if (!trafficWasEnabled && fColumns > 0) {
		while (fCars.size() < kMaximumCars)
			_SpawnCar();
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::Update(double deltaSeconds)
{
	if (fColumns <= 0 || fRows <= 0)
		return;

	const double delta = std::clamp(deltaSeconds, 0.0, 0.15);
	if (delta <= 0.0)
		return;

	fTime += delta;
	_UpdateMonster(delta);
	_UpdateFires(delta);
	_UpdateTanks(delta);
	_UpdateJets(delta);
	_UpdateCars(delta);
	_UpdateShells(delta);
	_UpdateParticles(delta);
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::Columns() const
{
	return fColumns;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::Rows() const
{
	return fRows;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::BlockWidth() const
{
	return fBlockWidth;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::BlockHeight() const
{
	return fBlockHeight;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::RoadWidth() const
{
	return fRoadWidth;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::RoadHeight() const
{
	return fRoadHeight;
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool
Engine::IsInside(int32_t x, int32_t y) const
{
	return x >= 0 && x < fColumns && y >= 0 && y < fRows;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const Cell&
Engine::CellAt(int32_t x, int32_t y) const
{
	static const Cell empty;
	if (!IsInside(x, y))
		return empty;
	return fCells[static_cast<std::size_t>(y) * fColumns + x];
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Building>&
Engine::Buildings() const
{
	return fBuildings;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const Monster&
Engine::MonsterState() const
{
	return fMonster;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Fire>&
Engine::Fires() const
{
	return fFires;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Smoke>&
Engine::SmokeParticles() const
{
	return fSmoke;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Explosion>&
Engine::Explosions() const
{
	return fExplosions;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Tank>&
Engine::Tanks() const
{
	return fTanks;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Jet>&
Engine::Jets() const
{
	return fJets;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Shell>&
Engine::Shells() const
{
	return fShells;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const std::vector<Car>&
Engine::Cars() const
{
	return fCars;
}
//---------------------------------------------------------------------------------------------------------------------------------//


const Settings&
Engine::CurrentSettings() const
{
	return fSettings;
}
//---------------------------------------------------------------------------------------------------------------------------------//


double
Engine::ElapsedTime() const
{
	return fTime;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::BuildingCount() const
{
	return static_cast<int32_t>(fBuildings.size());
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::DestroyedBuildings() const
{
	return fDestroyedBuildings;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::RubbleCount() const
{
	return fRubbleCount;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_Clear()
{
	fCells.clear();
	fBuildings.clear();
	fFires.clear();
	fSmoke.clear();
	fExplosions.clear();
	fTanks.clear();
	fJets.clear();
	fShells.clear();
	fCars.clear();
	fMonster = Monster();
	fDestroyedBuildings = 0;
	fRubbleCount = 0;
	fTime = 0.0;
	fBreathTick = 0.0;
	fTankSpawnTimer = 0.0;
	fJetSpawnTimer = 0.0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_BuildCity(uint32_t)
{
	for (int32_t y = 0; y < fRows; y++) {
		for (int32_t x = 0; x < fColumns; x++) {
			const int32_t localX = x % fBlockWidth;
			const int32_t localY = y % fBlockHeight;
			Cell& cell = fCells[static_cast<std::size_t>(y) * fColumns + x];
			if (localX < fRoadWidth || localY < fRoadHeight) {
				cell.tile = Tile::kRoad;
				cell.shade = (localY < fRoadHeight ? 0 : 1);
			} else {
				cell.tile = Tile::kPavement;
				cell.shade = 0;
			}
		}
	}

	for (int32_t top = 0; top < fRows; top += fBlockHeight) {
		for (int32_t left = 0; left < fColumns; left += fBlockWidth) {
			const int32_t interiorLeft = left + fRoadWidth + 1;
			const int32_t interiorTop = top + fRoadHeight + 1;
			const int32_t interiorRight = std::min(left + fBlockWidth - 1,
				fColumns - 1);
			const int32_t interiorBottom = std::min(top + fBlockHeight - 1,
				fRows - 1);
			if (interiorLeft > interiorRight || interiorTop > interiorBottom)
				continue;
			_BuildBlock(interiorLeft, interiorTop, interiorRight,
				interiorBottom);
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_BuildBlock(int32_t left, int32_t top, int32_t right, int32_t bottom)
{
	const int32_t width = right - left + 1;
	const int32_t height = bottom - top + 1;
	if (width < 2 || height < 2)
		return;

	const double buildingChance = 0.42 + fSettings.density * 0.065;
	if (!_Chance(buildingChance)) {
		for (int32_t y = top; y <= bottom; y++) {
			for (int32_t x = left; x <= right; x++) {
				Cell& cell = fCells[static_cast<std::size_t>(y) * fColumns
					+ x];
				cell.tile = _Chance(0.11) ? Tile::kTree : Tile::kGrass;
				cell.building = -1;
				cell.shade = _RandomInt(0, 2);
			}
		}
		return;
	}

	_AddBuilding(left, top, right, bottom);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_AddBuilding(int32_t left, int32_t top, int32_t right, int32_t bottom)
{
	if (left > right || top > bottom)
		return;

	const int32_t width = right - left + 1;
	const int32_t height = bottom - top + 1;
	if (width < 2 || height < 2)
		return;

	Building building;
	building.x = left;
	building.y = top;
	building.width = width;
	building.height = height;
	building.remaining = width * height;
	building.shade = _RandomInt(0, 7);
	building.capacity = building.remaining;
	fBuildings.push_back(building);

	const int32_t index = static_cast<int32_t>(fBuildings.size()) - 1;
	for (int32_t y = top; y <= bottom; y++) {
		for (int32_t x = left; x <= right; x++) {
			Cell& cell = fCells[static_cast<std::size_t>(y) * fColumns + x];
			cell.tile = Tile::kBuilding;
			cell.building = index;
			cell.shade = building.shade;
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//

void
Engine::_PlaceMonster()
{
	fMonster = Monster();
	fMonster.x = fColumns * 0.5;
	fMonster.y = fRows * 0.5;
	fMonster.heading = _Random(0.0, kPi * 2.0);
	fMonster.speed = _MonsterSpeed();
	fMonster.attackTimer = 2.5;
	fMonster.turnTimer = 1.0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_PlaceInitialActors()
{
	if (fSettings.military) {
		for (std::size_t index = 0; index < kMaximumTanks; index++)
			_SpawnTank();
		_SpawnJet();
	}
	fTankSpawnTimer = fTime + 5.0;
	fJetSpawnTimer = fTime + 9.0;

	if (fSettings.traffic) {
		while (fCars.size() < kMaximumCars)
			_SpawnCar();
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_SpawnCar()
{
	if (fCars.size() >= kMaximumCars || fColumns <= 0 || fRows <= 0)
		return;

	Car car;
	car.horizontal = _Chance(0.6);
	car.direction = _Chance(0.5) ? 1 : -1;
	car.speed = _Random(2.4, 5.4);
	car.shade = _RandomInt(0, 5);
	_RespawnCar(car);
	fCars.push_back(car);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_RespawnCar(Car& car)
{
	if (car.horizontal) {
		const int32_t blockCount = std::max(1, fRows / fBlockHeight);
		int32_t block = _RandomInt(0, blockCount - 1);
		double y = block * fBlockHeight + fRoadHeight * 0.5 + 0.5;
		while (y >= fRows - 1.0 && block > 0) {
			block--;
			y = block * fBlockHeight + fRoadHeight * 0.5 + 0.5;
		}
		car.y = std::clamp(y, 0.5, static_cast<double>(fRows) - 1.5);
		car.x = _Random(1.0, static_cast<double>(fColumns) - 2.0);
	} else {
		const int32_t blockCount = std::max(1, fColumns / fBlockWidth);
		int32_t block = _RandomInt(0, blockCount - 1);
		double x = block * fBlockWidth + fRoadWidth * 0.5 + 0.5;
		while (x >= fColumns - 1.0 && block > 0) {
			block--;
			x = block * fBlockWidth + fRoadWidth * 0.5 + 0.5;
		}
		car.x = std::clamp(x, 0.5, static_cast<double>(fColumns) - 1.5);
		car.y = _Random(1.0, static_cast<double>(fRows) - 2.0);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_SpawnTank()
{
	if (fTanks.size() >= kMaximumTanks || fColumns <= 0 || fRows <= 0)
		return;

	Tank tank;
	_ChooseTankLane(tank);
	fTanks.push_back(tank);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_SpawnJet()
{
	if (fJets.size() >= kMaximumJets || fColumns <= 0 || fRows <= 0)
		return;

	Jet jet;
	const bool fromLeft = _Chance(0.5);
	jet.x = fromLeft ? -8.0 : fColumns + 8.0;
	jet.y = _Random(4.0, static_cast<double>(fRows) - 4.0);
	const double targetX = fMonster.x + _Random(-5.0, 5.0);
	const double targetY = fMonster.y + _Random(-5.0, 5.0);
	jet.heading = std::atan2(targetY - jet.y, targetX - jet.x);
	const double speed = _Random(22.0, 28.0);
	jet.vx = std::cos(jet.heading) * speed;
	jet.vy = std::sin(jet.heading) * speed;
	jet.fireTimer = _Random(0.7, 1.4);
	fJets.push_back(jet);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_ChooseTankLane(Tank& tank)
{
	tank.horizontal = _Chance(0.55);
	tank.direction = _Chance(0.5) ? 1 : -1;
	tank.speed = _Random(1.0, 2.2);
	tank.fireTimer = _Random(1.0, 3.0);

	if (tank.horizontal) {
		const int32_t blockCount = std::max(1, fRows / fBlockHeight);
		int32_t block = _RandomInt(0, blockCount - 1);
		double y = block * fBlockHeight + fRoadHeight * 0.5 + 0.5;
		while (y >= fRows - 1.0 && block > 0) {
			block--;
			y = block * fBlockHeight + fRoadHeight * 0.5 + 0.5;
		}
		tank.y = std::clamp(y, 0.5, static_cast<double>(fRows) - 1.5);
		tank.x = _Random(1.0, static_cast<double>(fColumns) - 2.0);
		tank.heading = tank.direction > 0 ? 0.0 : kPi;
	} else {
		const int32_t blockCount = std::max(1, fColumns / fBlockWidth);
		int32_t block = _RandomInt(0, blockCount - 1);
		double x = block * fBlockWidth + fRoadWidth * 0.5 + 0.5;
		while (x >= fColumns - 1.0 && block > 0) {
			block--;
			x = block * fBlockWidth + fRoadWidth * 0.5 + 0.5;
		}
		tank.x = std::clamp(x, 0.5, static_cast<double>(fColumns) - 1.5);
		tank.y = _Random(1.0, static_cast<double>(fRows) - 2.0);
		tank.heading = tank.direction > 0 ? kPi * 0.5 : -kPi * 0.5;
	}
	tank.turret = tank.heading;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_ChooseMonsterTarget()
{
	if (fBuildings.empty()) {
		fMonster.targetX = -1.0;
		fMonster.targetY = -1.0;
		return;
	}

	double bestDistance = std::numeric_limits<double>::max();
	double bestX = -1.0;
	double bestY = -1.0;
	const int32_t attemptCount = std::min<int32_t>(
		static_cast<int32_t>(fBuildings.size()), 32);
	for (int32_t attempt = 0; attempt < attemptCount; attempt++) {
		const int32_t index = _RandomInt(0,
			static_cast<int32_t>(fBuildings.size()) - 1);
		const Building& building = fBuildings[static_cast<std::size_t>(index)];
		if (building.destroyed)
			continue;

		const double x = building.x + building.width * 0.5;
		const double y = building.y + building.height * 0.5;
		const double distance = std::hypot(x - fMonster.x, y - fMonster.y);
		if (distance < bestDistance) {
			bestDistance = distance;
			bestX = x;
			bestY = y;
		}
	}

	if (bestX < 0.0) {
		fMonster.targetX = -1.0;
		fMonster.targetY = -1.0;
		return;
	}

	fMonster.targetX = bestX;
	fMonster.targetY = bestY;
	fMonster.heading = std::atan2(bestY - fMonster.y, bestX - fMonster.x)
		+ _Random(-0.18, 0.18);
}
//---------------------------------------------------------------------------------------------------------------------------------//


double
Engine::_Random(double minimum, double maximum)
{
	if (minimum >= maximum)
		return minimum;
	std::uniform_real_distribution<double> distribution(minimum, maximum);
	return distribution(fRandomEngine);
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
Engine::_RandomInt(int32_t minimum, int32_t maximum)
{
	if (minimum >= maximum)
		return minimum;
	std::uniform_int_distribution<int32_t> distribution(minimum, maximum);
	return distribution(fRandomEngine);
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool
Engine::_Chance(double probability)
{
	if (probability <= 0.0)
		return false;
	if (probability >= 1.0)
		return true;
	return _Random(0.0, 1.0) < probability;
}
//---------------------------------------------------------------------------------------------------------------------------------//


double
Engine::_MonsterSpeed() const
{
	return 1.0 + fSettings.speed * 0.45;
}
//---------------------------------------------------------------------------------------------------------------------------------//

void
Engine::_UpdateMonster(double delta)
{
	double speed = _MonsterSpeed();
	if (fMonster.breathTimer > 0.0) {
		_ApplyBreath(delta);
		fMonster.breathTimer -= delta;
		speed *= 0.18;
	}

	fMonster.attackTimer -= delta;
	if (fMonster.attackTimer <= 0.0 && fMonster.breathTimer <= 0.0)
		_StartBreath();

	fMonster.turnTimer -= delta;
	if (fMonster.turnTimer <= 0.0 && fMonster.breathTimer <= 0.0) {
		if (_Chance(0.7))
			_ChooseMonsterTarget();
		else
			fMonster.heading += _Random(-0.9, 0.9);
		fMonster.turnTimer = _Random(1.5, 3.2);
	}

	const double step = speed * delta;
	fMonster.x += std::cos(fMonster.heading) * step;
	fMonster.y += std::sin(fMonster.heading) * step;
	fMonster.walkPhase += step * 2.4;

	bool hitBoundary = false;
	if (fMonster.x < 2.0) {
		fMonster.x = 2.0;
		hitBoundary = true;
	} else if (fMonster.x > fColumns - 2.0) {
		fMonster.x = fColumns - 2.0;
		hitBoundary = true;
	}
	if (fMonster.y < 2.0) {
		fMonster.y = 2.0;
		hitBoundary = true;
	} else if (fMonster.y > fRows - 2.0) {
		fMonster.y = fRows - 2.0;
		hitBoundary = true;
	}
	if (hitBoundary) {
		fMonster.heading = std::atan2(fRows * 0.5 - fMonster.y,
			fColumns * 0.5 - fMonster.x) + _Random(-0.25, 0.25);
		fMonster.targetX = -1.0;
		fMonster.targetY = -1.0;
	}

	if (fMonster.targetX >= 0.0
		&& std::hypot(fMonster.targetX - fMonster.x,
			fMonster.targetY - fMonster.y) < 3.5) {
		fMonster.targetX = -1.0;
		fMonster.targetY = -1.0;
	}

	const double forwardX = std::cos(fMonster.heading);
	const double forwardY = std::sin(fMonster.heading);
	_DestroyBuildingsAt(fMonster.x, fMonster.y, 1.35);
	_DestroyBuildingsAt(fMonster.x + forwardX * 1.6,
		fMonster.y + forwardY * 1.6, 1.1);
	_DestroyBuildingsAt(fMonster.x + forwardX * 3.0,
		fMonster.y + forwardY * 3.0, 0.95);
	_DestroyBuildingsAt(fMonster.x - forwardX * 1.6,
		fMonster.y - forwardY * 1.6, 1.0);
	_SmashArea(fMonster.x, fMonster.y, 1.15, false);
	_SmashArea(fMonster.x + forwardX * 1.6, fMonster.y + forwardY * 1.6,
		1.0, false);
	_SmashArea(fMonster.x + forwardX * 3.0, fMonster.y + forwardY * 3.0,
		0.9, false);
	_SmashArea(fMonster.x - forwardX * 1.6, fMonster.y - forwardY * 1.6,
		1.0, false);

	for (Tank& tank : fTanks) {
		if (std::hypot(tank.x - fMonster.x, tank.y - fMonster.y) < 2.8) {
			_SpawnExplosion(tank.x, tank.y, 2.4);
			_ChooseTankLane(tank);
		}
	}
	for (Car& car : fCars) {
		if (std::hypot(car.x - fMonster.x, car.y - fMonster.y) < 1.8)
			_RespawnCar(car);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_StartBreath()
{
	fMonster.breathTimer = 1.0;
	fMonster.attackTimer = _Random(4.0, 8.0);
	fBreathTick = 0.0;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_ApplyBreath(double delta)
{
	fBreathTick -= delta;
	if (fBreathTick > 0.0)
		return;
	fBreathTick = 0.065;

	const double angle = fMonster.heading;
	for (double distance = 1.5; distance <= 14.0; distance += 1.0) {
		const double centreX = fMonster.x + std::cos(angle) * distance;
		const double centreY = fMonster.y + std::sin(angle) * distance;
		const double radius = 0.45 + distance * 0.16;
		const int32_t minimumX = static_cast<int32_t>(
			std::floor(centreX - radius));
		const int32_t maximumX = static_cast<int32_t>(
			std::ceil(centreX + radius));
		const int32_t minimumY = static_cast<int32_t>(
			std::floor(centreY - radius));
		const int32_t maximumY = static_cast<int32_t>(
			std::ceil(centreY + radius));

		for (int32_t y = minimumY; y <= maximumY; y++) {
			for (int32_t x = minimumX; x <= maximumX; x++) {
				if (!IsInside(x, y))
					continue;
				const double dx = x + 0.5 - centreX;
				const double dy = y + 0.5 - centreY;
				if (dx * dx + dy * dy <= radius * radius)
					_SmashCell(x, y, true);
			}
		}

		if (distance >= 13.0 && _Chance(0.2))
			_SpawnExplosion(centreX, centreY, radius + 1.0);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_UpdateFires(double delta)
{
	const std::size_t count = fFires.size();
	for (std::size_t index = 0; index < count; index++) {
		Fire& fire = fFires[index];
		fire.age += delta;
		if (fire.age >= fire.lifetime)
			continue;

		fire.spreadTimer -= delta;
		if (fire.spreadTimer > 0.0)
			continue;
		fire.spreadTimer = _Random(0.9, 2.0);

		const double fireX = fire.x;
		const double fireY = fire.y;
		if (_Chance(0.35)) {
			_SpawnSmoke(fireX, fireY, _Random(0.5, 1.1),
				_Random(-0.9, 0.9), _Random(-0.9, 0.9));
		}
		if (fSettings.fire > 0
			&& _Chance(0.04 + fSettings.fire * 0.025)) {
			const int32_t x = static_cast<int32_t>(std::floor(fireX))
				+ _RandomInt(-2, 2);
			const int32_t y = static_cast<int32_t>(std::floor(fireY))
				+ _RandomInt(-2, 2);
			if (IsInside(x, y) && CellAt(x, y).tile == Tile::kBuilding)
				_SmashCell(x, y, false);
		}
	}

	fFires.erase(std::remove_if(fFires.begin(), fFires.end(),
		[](const Fire& fire) { return fire.age >= fire.lifetime; }),
		fFires.end());
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_UpdateTanks(double delta)
{
	for (Tank& tank : fTanks) {
		const double step = tank.speed * delta;
		if (tank.horizontal)
			tank.x += tank.direction * step;
		else
			tank.y += tank.direction * step;

		if (!IsInside(static_cast<int32_t>(std::floor(tank.x)),
			static_cast<int32_t>(std::floor(tank.y)))) {
			_ChooseTankLane(tank);
			continue;
		}

		tank.turret = std::atan2(fMonster.y - tank.y, fMonster.x - tank.x);
		const double distance = std::hypot(fMonster.x - tank.x,
			fMonster.y - tank.y);
		tank.fireTimer -= delta;
		if (distance < 26.0 && tank.fireTimer <= 0.0) {
			tank.fireTimer = _Random(2.0, 4.2);
			if (fShells.size() < kMaximumShells) {
				Shell shell;
				shell.x = tank.x;
				shell.y = tank.y;
				const double angle = tank.turret + _Random(-0.08, 0.08);
				const double shellSpeed = _Random(16.0, 22.0);
				shell.vx = std::cos(angle) * shellSpeed;
				shell.vy = std::sin(angle) * shellSpeed;
				fShells.push_back(shell);
				_SpawnExplosion(tank.x + std::cos(tank.turret) * 1.1,
					tank.y + std::sin(tank.turret) * 1.1, 0.8);
			}
		}

		if (distance < 2.6) {
			_SpawnExplosion(tank.x, tank.y, 2.4);
			_ChooseTankLane(tank);
		}
	}

	if (fSettings.military && fTanks.size() < kMaximumTanks
		&& fTime >= fTankSpawnTimer) {
		_SpawnTank();
		fTankSpawnTimer = fTime + _Random(5.0, 9.0);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_UpdateJets(double delta)
{
	for (std::size_t index = 0; index < fJets.size();) {
		Jet& jet = fJets[index];
		jet.x += jet.vx * delta;
		jet.y += jet.vy * delta;
		jet.age += delta;
		jet.fireTimer -= delta;

		const double distance = std::hypot(fMonster.x - jet.x,
			fMonster.y - jet.y);
		if (jet.fireTimer <= 0.0 && distance < 38.0
			&& fShells.size() < kMaximumShells) {
			Shell missile;
			missile.x = jet.x;
			missile.y = jet.y;
			const double angle = std::atan2(fMonster.y - jet.y,
				fMonster.x - jet.x);
			const double speed = 30.0;
			missile.vx = std::cos(angle) * speed;
			missile.vy = std::sin(angle) * speed;
			missile.lifetime = 1.1;
			missile.missile = true;
			fShells.push_back(missile);
			jet.fireTimer = 1000.0;
			_SpawnSmoke(jet.x - std::cos(jet.heading) * 1.8,
				jet.y - std::sin(jet.heading) * 1.8, 0.35,
				-std::cos(jet.heading) * 0.4,
				-std::sin(jet.heading) * 0.4);
		}

		const bool outside = jet.x < -12.0 || jet.x > fColumns + 12.0
			|| jet.y < -12.0 || jet.y > fRows + 12.0;
		if (jet.age > 1.0 && outside)
			fJets.erase(fJets.begin() + index);
		else
			index++;
	}

	if (fSettings.military && fJets.size() < kMaximumJets
		&& fTime >= fJetSpawnTimer) {
		_SpawnJet();
		fJetSpawnTimer = fTime + _Random(8.0, 14.0);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_UpdateCars(double delta)
{
	for (Car& car : fCars) {
		const double step = car.speed * delta;
		if (car.horizontal)
			car.x += car.direction * step;
		else
			car.y += car.direction * step;

		if (!IsInside(static_cast<int32_t>(std::floor(car.x)),
			static_cast<int32_t>(std::floor(car.y)))
			|| std::hypot(car.x - fMonster.x, car.y - fMonster.y) < 1.8) {
			_RespawnCar(car);
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_UpdateShells(double delta)
{
	for (std::size_t index = 0; index < fShells.size();) {
		Shell& shell = fShells[index];
		shell.x += shell.vx * delta;
		shell.y += shell.vy * delta;
		shell.age += delta;

		bool remove = false;
		if (shell.age >= shell.lifetime) {
			_SpawnExplosion(shell.x, shell.y, 1.3);
			remove = true;
		} else if (!IsInside(static_cast<int32_t>(std::floor(shell.x)),
			static_cast<int32_t>(std::floor(shell.y)))) {
			remove = true;
		} else if (std::hypot(shell.x - fMonster.x,
			shell.y - fMonster.y) < 1.4) {
			_SpawnExplosion(shell.x, shell.y, 1.6);
			remove = true;
		}

		if (remove)
			fShells.erase(fShells.begin() + index);
		else
			index++;
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_UpdateParticles(double delta)
{
	for (Smoke& smoke : fSmoke) {
		smoke.age += delta;
		smoke.x += smoke.driftX * delta;
		smoke.y += smoke.driftY * delta;
		smoke.size += delta * 0.35;
	}
	fSmoke.erase(std::remove_if(fSmoke.begin(), fSmoke.end(),
		[](const Smoke& smoke) { return smoke.age >= smoke.lifetime; }),
		fSmoke.end());

	for (Explosion& explosion : fExplosions)
		explosion.age += delta;
	fExplosions.erase(std::remove_if(fExplosions.begin(), fExplosions.end(),
		[](const Explosion& explosion) {
			return explosion.age >= explosion.lifetime;
		}), fExplosions.end());
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_DestroyBuildingsAt(double x, double y, double radius)
{
	std::vector<int32_t> buildingIndexes;
	const int32_t minimumX = static_cast<int32_t>(std::floor(x - radius));
	const int32_t maximumX = static_cast<int32_t>(std::ceil(x + radius));
	const int32_t minimumY = static_cast<int32_t>(std::floor(y - radius));
	const int32_t maximumY = static_cast<int32_t>(std::ceil(y + radius));
	const double squaredRadius = (radius + 0.35) * (radius + 0.35);
	for (int32_t cellY = minimumY; cellY <= maximumY; cellY++) {
		for (int32_t cellX = minimumX; cellX <= maximumX; cellX++) {
			if (!IsInside(cellX, cellY))
				continue;
			const double dx = cellX + 0.5 - x;
			const double dy = cellY + 0.5 - y;
			if (dx * dx + dy * dy > squaredRadius)
				continue;
			const Cell& cell = CellAt(cellX, cellY);
			if (cell.tile != Tile::kBuilding || cell.building < 0)
				continue;
			if (std::find(buildingIndexes.begin(), buildingIndexes.end(),
				cell.building) == buildingIndexes.end()) {
				buildingIndexes.push_back(cell.building);
			}
		}
	}

	for (int32_t buildingIndex : buildingIndexes) {
		if (buildingIndex < 0
			|| buildingIndex >= static_cast<int32_t>(fBuildings.size())) {
			continue;
		}
		Building& building = fBuildings[static_cast<std::size_t>(buildingIndex)];
		if (building.destroyed)
			continue;
		building.destroyed = true;
		building.remaining = 0;
		fDestroyedBuildings++;
		for (int32_t buildingY = building.y;
			buildingY < building.y + building.height; buildingY++) {
			for (int32_t buildingX = building.x;
				buildingX < building.x + building.width; buildingX++) {
				Cell& cell = fCells[static_cast<std::size_t>(buildingY)
					* fColumns + buildingX];
				if (cell.tile != Tile::kBuilding
					|| cell.building != buildingIndex) {
					continue;
				}
				cell.tile = Tile::kRubble;
				cell.building = -1;
				cell.shade = _RandomInt(0, 3);
				fRubbleCount++;
			}
		}

		const double centreX = building.x + building.width * 0.5;
		const double centreY = building.y + building.height * 0.5;
		const double explosionRadius
			= std::max(building.width, building.height) * 0.95;
		_SpawnExplosion(centreX, centreY, explosionRadius);
		for (int32_t burst = 0; burst < 5; burst++) {
			const int32_t fireX = _RandomInt(building.x,
				building.x + building.width - 1);
			const int32_t fireY = _RandomInt(building.y,
				building.y + building.height - 1);
			_SpawnFire(fireX, fireY, 1.6);
			_SpawnSmoke(fireX + 0.5, fireY + 0.5,
				_Random(0.8, 1.5), _Random(-0.7, 0.7),
				_Random(-0.9, 0.3));
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_SmashArea(double x, double y, double radius, bool explosive)
{
	const int32_t minimumX = static_cast<int32_t>(std::floor(x - radius));
	const int32_t maximumX = static_cast<int32_t>(std::ceil(x + radius));
	const int32_t minimumY = static_cast<int32_t>(std::floor(y - radius));
	const int32_t maximumY = static_cast<int32_t>(std::ceil(y + radius));
	const double squaredRadius = (radius + 0.35) * (radius + 0.35);

	for (int32_t cellY = minimumY; cellY <= maximumY; cellY++) {
		for (int32_t cellX = minimumX; cellX <= maximumX; cellX++) {
			if (!IsInside(cellX, cellY))
				continue;
			const double dx = cellX + 0.5 - x;
			const double dy = cellY + 0.5 - y;
			if (dx * dx + dy * dy <= squaredRadius)
				_SmashCell(cellX, cellY, explosive);
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


bool
Engine::_SmashCell(int32_t x, int32_t y, bool explosive)
{
	if (!IsInside(x, y))
		return false;

	Cell& cell = fCells[static_cast<std::size_t>(y) * fColumns + x];
	if (cell.tile == Tile::kTree) {
		cell.tile = Tile::kGrass;
		return false;
	}
	if (cell.tile != Tile::kBuilding)
		return false;

	const int32_t buildingIndex = cell.building;
	cell.tile = Tile::kRubble;
	cell.building = -1;
	cell.shade = _RandomInt(0, 3);
	fRubbleCount++;

	if (buildingIndex >= 0
		&& buildingIndex < static_cast<int32_t>(fBuildings.size())) {
		Building& building = fBuildings[static_cast<std::size_t>(
			buildingIndex)];
		if (!building.destroyed) {
			building.remaining--;
			const int32_t collapseThreshold = std::max(1,
				building.capacity / 3);
			if (building.remaining <= collapseThreshold) {
				building.destroyed = true;
				fDestroyedBuildings++;
				for (int32_t buildingY = building.y;
					buildingY < building.y + building.height; buildingY++) {
					for (int32_t buildingX = building.x;
						buildingX < building.x + building.width; buildingX++) {
						Cell& remainingCell = fCells[
							static_cast<std::size_t>(buildingY) * fColumns
								+ buildingX];
						if (remainingCell.tile != Tile::kBuilding
							|| remainingCell.building != buildingIndex) {
							continue;
						}
						remainingCell.tile = Tile::kRubble;
						remainingCell.building = -1;
						remainingCell.shade = _RandomInt(0, 3);
						fRubbleCount++;
					}
				}
				building.remaining = 0;
				_SpawnExplosion(building.x + building.width * 0.5,
					building.y + building.height * 0.5,
					std::max(building.width, building.height) * 0.7);
			}
		}
	}

	double fireChance = 0.04 + fSettings.fire * 0.03;
	if (explosive)
		fireChance = std::min(0.85, fireChance * 2.0 + 0.2);
	if (_Chance(fireChance))
		_SpawnFire(x, y, explosive ? 1.4 : 1.0);
	if (_Chance(0.1)) {
		_SpawnSmoke(x + 0.5, y + 0.5, _Random(0.4, 1.0),
			_Random(-0.7, 0.7), _Random(-0.7, 0.7));
	}
	return true;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_SpawnFire(int32_t x, int32_t y, double chanceScale)
{
	if (fFires.size() >= kMaximumFires)
		return;

	Fire fire;
	fire.x = x + _Random(0.15, 0.85);
	fire.y = y + _Random(0.15, 0.85);
	fire.lifetime = _Random(3.5, 7.5) * std::clamp(chanceScale, 0.5, 1.6);
	fire.spreadTimer = _Random(0.8, 1.8);
	fFires.push_back(fire);

	if (_Chance(0.55)) {
		_SpawnSmoke(fire.x, fire.y, _Random(0.5, 1.0),
			_Random(-0.9, 0.9), _Random(-0.9, 0.9));
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_SpawnSmoke(double x, double y, double size, double driftX,
	double driftY)
{
	if (fSmoke.size() >= kMaximumSmoke)
		return;

	Smoke smoke;
	smoke.x = x;
	smoke.y = y;
	smoke.lifetime = _Random(2.5, 5.0);
	smoke.size = size;
	smoke.driftX = driftX;
	smoke.driftY = driftY;
	fSmoke.push_back(smoke);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
Engine::_SpawnExplosion(double x, double y, double radius)
{
	if (fExplosions.size() >= kMaximumExplosions)
		return;

	Explosion explosion;
	explosion.x = x;
	explosion.y = y;
	explosion.radius = std::max(0.5, radius) * _Random(0.85, 1.2);
	explosion.lifetime = _Random(0.4, 0.8);
	fExplosions.push_back(explosion);
}
//---------------------------------------------------------------------------------------------------------------------------------//


}
