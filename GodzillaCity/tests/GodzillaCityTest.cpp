#include "../src/GodzillaCityEngine.h"

#include <cassert>
#include <cmath>
#include <iostream>


namespace {

using godzillac::Engine;
using godzillac::Settings;
using godzillac::Tile;


Settings
test_settings()
{
	Settings settings;
	settings.speed = 10;
	settings.fire = 10;
	settings.density = 7;
	settings.night = true;
	settings.military = true;
	settings.traffic = true;
	return settings;
}
//---------------------------------------------------------------------------------------------------------------------------------//


int32_t
count_tiles(const Engine& engine, Tile tile)
{
	int32_t count = 0;
	for (int32_t y = 0; y < engine.Rows(); y++) {
		for (int32_t x = 0; x < engine.Columns(); x++) {
			if (engine.CellAt(x, y).tile == tile)
				count++;
		}
	}
	return count;
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_city_generation()
{
	Engine engine(1234);
	Settings settings = test_settings();
	settings.military = false;
	settings.traffic = false;
	engine.Generate(120, 80, settings, 1234);

	assert(engine.Columns() == 120);
	assert(engine.Rows() == 80);
	assert(engine.BlockWidth() >= 10);
	assert(engine.BlockHeight() >= 10);
	assert(engine.BuildingCount() > 0);
	assert(count_tiles(engine, Tile::kRoad) > 0);
	assert(count_tiles(engine, Tile::kPavement) > 0);
	assert(count_tiles(engine, Tile::kBuilding) > 0);
	assert(count_tiles(engine, Tile::kGrass) > 0);

	for (int32_t y = 0; y < engine.Rows(); y++) {
		for (int32_t x = 0; x < engine.Columns(); x++) {
			const godzillac::Cell& cell = engine.CellAt(x, y);
			if (cell.tile == Tile::kBuilding) {
				assert(cell.building >= 0);
				assert(cell.building
					< static_cast<int32_t>(engine.Buildings().size()));
				const godzillac::Building& building
					= engine.Buildings()[static_cast<std::size_t>(
						cell.building)];
				assert(x >= building.x);
				assert(y >= building.y);
				assert(x < building.x + building.width);
				assert(y < building.y + building.height);
			} else {
				assert(cell.building == -1);
			}
		}
	}
	for (std::size_t index = 0; index < engine.Buildings().size(); index++) {
		int32_t remaining = 0;
		for (int32_t y = 0; y < engine.Rows(); y++) {
			for (int32_t x = 0; x < engine.Columns(); x++) {
				const godzillac::Cell& cell = engine.CellAt(x, y);
				if (cell.tile == Tile::kBuilding
					&& cell.building == static_cast<int32_t>(index)) {
					remaining++;
				}
			}
		}
		assert(remaining == engine.Buildings()[index].remaining);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_generation_is_deterministic()
{
	Engine first(99);
	Engine second(99);
	Settings settings = test_settings();
	settings.military = false;
	settings.traffic = false;
	first.Generate(100, 70, settings, 42);
	second.Generate(100, 70, settings, 42);

	assert(first.BuildingCount() == second.BuildingCount());
	for (int32_t y = 0; y < first.Rows(); y++) {
		for (int32_t x = 0; x < first.Columns(); x++) {
			const godzillac::Cell& left = first.CellAt(x, y);
			const godzillac::Cell& right = second.CellAt(x, y);
			assert(left.tile == right.tile);
			assert(left.building == right.building);
			assert(left.shade == right.shade);
		}
	}
	for (std::size_t index = 0; index < first.Buildings().size(); index++) {
		const godzillac::Building& left = first.Buildings()[index];
		const godzillac::Building& right = second.Buildings()[index];
		assert(left.x == right.x);
		assert(left.y == right.y);
		assert(left.width == right.width);
		assert(left.height == right.height);
		assert(left.capacity == right.capacity);
		assert(left.shade == right.shade);
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_monster_moves_and_destroys()
{
	// Seed 48 destroys a building well inside the simulation window under
	// both libc++ and libstdc++, whose random distributions differ.
	Engine engine(48);
	Settings settings = test_settings();
	settings.military = false;
	settings.traffic = false;
	engine.Generate(120, 80, settings, 48);

	const double startX = engine.MonsterState().x;
	const double startY = engine.MonsterState().y;
	for (int32_t step = 0; step < 20; step++)
		engine.Update(0.05);

	const godzillac::Monster& monster = engine.MonsterState();
	assert(std::hypot(monster.x - startX, monster.y - startY) > 0.5);
	assert(monster.x >= 0.0 && monster.x <= engine.Columns());
	assert(monster.y >= 0.0 && monster.y <= engine.Rows());
	assert(monster.walkPhase > 0.0);

	for (int32_t step = 0; step < 1800; step++)
		engine.Update(0.05);

	assert(engine.ElapsedTime() > 90.0);
	assert(engine.RubbleCount() > 0);
	assert(engine.DestroyedBuildings() > 0);
	assert(monster.x >= 0.0 && monster.x <= engine.Columns());
	assert(monster.y >= 0.0 && monster.y <= engine.Rows());
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_fire_and_smoke_stay_bounded()
{
	Engine engine(21);
	Settings settings = test_settings();
	settings.military = false;
	settings.traffic = false;
	engine.Generate(100, 70, settings, 21);

	bool sawFire = false;
	bool sawSmoke = false;
	for (int32_t step = 0; step < 1200; step++) {
		engine.Update(0.05);
		if (!engine.Fires().empty())
			sawFire = true;
		if (!engine.SmokeParticles().empty())
			sawSmoke = true;

		for (const godzillac::Fire& fire : engine.Fires()) {
			assert(fire.x >= 0.0 && fire.x < engine.Columns());
			assert(fire.y >= 0.0 && fire.y < engine.Rows());
			assert(fire.age <= fire.lifetime);
		}
		for (const godzillac::Smoke& smoke : engine.SmokeParticles()) {
			assert(std::isfinite(smoke.x));
			assert(std::isfinite(smoke.y));
			assert(smoke.age <= smoke.lifetime);
		}
		assert(engine.Fires().size() <= 220);
		assert(engine.SmokeParticles().size() <= 140);
		assert(engine.Explosions().size() <= 80);
		assert(engine.Shells().size() <= 24);
		assert(engine.Jets().size() <= 2);
	}
	assert(sawFire);
	assert(sawSmoke);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_settings_toggle_actors()
{
	Engine engine(55);
	Settings settings = test_settings();
	engine.Generate(100, 70, settings, 55);

	assert(engine.Tanks().size() == 3);
	assert(engine.Jets().size() == 1);
	assert(engine.Cars().size() == 10);

	Settings calm = settings;
	calm.military = false;
	calm.traffic = false;
	engine.SetSettings(calm);

	assert(engine.Tanks().empty());
	assert(engine.Jets().empty());
	assert(engine.Shells().empty());
	assert(engine.Cars().empty());

	engine.SetSettings(settings);
	assert(engine.Cars().size() == 10);

	for (int32_t step = 0; step < 12; step++)
		engine.Update(0.15);
	assert(!engine.Tanks().empty());
	assert(!engine.Jets().empty());
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_delta_is_clamped()
{
	Engine engine(66);
	Settings settings = test_settings();
	settings.military = false;
	settings.traffic = false;
	engine.Generate(80, 60, settings, 66);

	const double before = engine.ElapsedTime();
	engine.Update(10.0);
	assert(std::abs(engine.ElapsedTime() - before - 0.15) < 1.0e-9);

	engine.Update(-5.0);
	assert(std::abs(engine.ElapsedTime() - before - 0.15) < 1.0e-9);

	engine.Update(0.0);
	assert(std::abs(engine.ElapsedTime() - before - 0.15) < 1.0e-9);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_actors_stay_on_roads_and_in_bounds()
{
	Engine engine(88);
	Settings settings = test_settings();
	engine.Generate(120, 80, settings, 88);

	assert(engine.Tanks().size() == 3);
	assert(engine.Cars().size() == 10);

	for (const godzillac::Tank& tank : engine.Tanks()) {
		assert(tank.x >= 0.0 && tank.x < engine.Columns());
		assert(tank.y >= 0.0 && tank.y < engine.Rows());
		const godzillac::Cell& cell = engine.CellAt(
			static_cast<int32_t>(tank.x), static_cast<int32_t>(tank.y));
		assert(cell.tile == Tile::kRoad);
	}
	for (const godzillac::Car& car : engine.Cars()) {
		assert(car.x >= 0.0 && car.x < engine.Columns());
		assert(car.y >= 0.0 && car.y < engine.Rows());
		const godzillac::Cell& cell = engine.CellAt(
			static_cast<int32_t>(car.x), static_cast<int32_t>(car.y));
		assert(cell.tile == Tile::kRoad);
	}

	bool sawJetMissile = false;
	for (int32_t step = 0; step < 1200; step++) {
		engine.Update(0.05);
		for (const godzillac::Tank& tank : engine.Tanks()) {
			assert(tank.x >= 0.0 && tank.x < engine.Columns());
			assert(tank.y >= 0.0 && tank.y < engine.Rows());
		}
		for (const godzillac::Car& car : engine.Cars()) {
			assert(car.x >= 0.0 && car.x < engine.Columns());
			assert(car.y >= 0.0 && car.y < engine.Rows());
		}
		for (const godzillac::Shell& shell : engine.Shells()) {
			assert(shell.x >= 0.0 && shell.x < engine.Columns());
			assert(shell.y >= 0.0 && shell.y < engine.Rows());
			if (shell.missile)
				sawJetMissile = true;
		}
	}
	assert(sawJetMissile);
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_particles_stay_near_city()
{
	Engine engine(31415);
	Settings settings = test_settings();
	engine.Generate(100, 70, settings, 31415);

	for (int32_t step = 0; step < 2400; step++) {
		engine.Update(0.05);
		for (const godzillac::Explosion& explosion : engine.Explosions()) {
			assert(explosion.x > -20.0);
			assert(explosion.x < engine.Columns() + 20.0);
			assert(explosion.y > -20.0);
			assert(explosion.y < engine.Rows() + 20.0);
		}
		for (const godzillac::Smoke& smoke : engine.SmokeParticles()) {
			assert(smoke.x > -20.0);
			assert(smoke.x < engine.Columns() + 20.0);
			assert(smoke.y > -20.0);
			assert(smoke.y < engine.Rows() + 20.0);
		}
	}
}
//---------------------------------------------------------------------------------------------------------------------------------//


void
test_settings_are_clamped()
{
	Engine engine(5);
	Settings settings;
	settings.speed = 100;
	settings.fire = -10;
	settings.density = 99;
	settings.pixelSize = 1;
	settings.military = false;
	settings.traffic = false;
	engine.SetSettings(settings);

	assert(engine.CurrentSettings().speed == 10);
	assert(engine.CurrentSettings().fire == 0);
	assert(engine.CurrentSettings().density == 10);
	assert(engine.CurrentSettings().pixelSize == 4);
	assert(!engine.CurrentSettings().military);
	assert(!engine.CurrentSettings().traffic);

	assert(engine.CellAt(-1, 0).tile == Tile::kRoad);
	assert(engine.CellAt(100000, 100000).tile == Tile::kRoad);
}
//---------------------------------------------------------------------------------------------------------------------------------//

}


int
main()
{
	test_city_generation();
	test_generation_is_deterministic();
	test_monster_moves_and_destroys();
	test_fire_and_smoke_stay_bounded();
	test_settings_toggle_actors();
	test_delta_is_clamped();
	test_actors_stay_on_roads_and_in_bounds();
	test_particles_stay_near_city();
	test_settings_are_clamped();
	std::cout << "Godzilla City engine tests passed." << std::endl;
	return 0;
}
//---------------------------------------------------------------------------------------------------------------------------------//
