#pragma once

class UWorld;

namespace RogueBattleScenery
{
	// Called once when a battle world starts. Editor placement and gameplay actors stay intact.
	void BatchStaticProps(UWorld& World);
}
