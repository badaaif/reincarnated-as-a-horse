# The shared world

Start with [Four Idiots and a Cart](paddock/first-playable.md) for the next gameplay experiment. This page describes the longer-term physical world. The [current planet prototype](../Tools/Planet/README.md) covers a subset. The [front-end inventory](planet-inventory.md) and [ordered issues](backlog.md) connect that prototype to rideable terrain.

## Automatic world generation

The generator creates the physical world for open-ended exploration. Even the people who wrote it should be able to discover unfamiliar places. AI-generated narrative is excluded. The [optional adventure](paddock/adventure.md) is an authored proposal. It never requires the generator to produce a particular species, village or story.

### Planetary system

**Geography follows natural rules.** Terrain shapes drainage. Rivers flow downhill into lakes, seas or inland basins. Elevation, temperature and rainfall influence which plants grow where. Keep these relationships believable in the [low-poly diorama style](../AGENTS.md#art-direction).

**The primary planet is an Earth-sized sphere**, roughly 40,000 km around the equator. Players can circumnavigate it. Terrain and waterways must connect across map seams and remain continuous at the poles.

**The same laws of physics and chemistry apply throughout the system.** The primary planet retains Earth’s surface gravity and atmospheric composition across seeds. Other planets and moons can vary in size, gravity, atmosphere, temperature and ocean coverage.

**Planetary diversity includes** gas giants, frozen worlds, ocean planets, volcanic worlds and barren rocky planets. Moons can be habitable in their own right. Evaluate subsurface oceans separately from surface conditions so a frozen surface can conceal an environment where unfamiliar life could evolve.

**Generate a solar system around a star.** Simulate the orbits and gravitational interactions of multiple planets, moons and asteroids. On the primary planet, use rotation, axial tilt and orbital position to determine daylight and seasonal sunlight. Use the positions of the star and moons to calculate eclipses and tidal forces.

**Life can use different biochemistries.** Include Earth-like carbon-based life and variants adapted to extreme temperatures, pressures or unusual atmospheres. Model hypothetical alternatives with simplified rules for different solvents or molecular building blocks. Treat these alternatives as speculative. Evaluate each environment against each model separately, so a region unsuitable for one form of life could support another.

**Neighboring planets have independent histories.** Use statistical models to track each distant planet’s geology, climate and environment over time. Where conditions permit, life can originate independently and evolve its own lineages. Some planets may remain barren, while others may develop intelligent species and civilizations.

### Terrain and water

**Resolution adapts to the process and location.** Use coarse cells for planet-wide processes, finer cells for regional ecosystems and detailed terrain near players.

**Planet geometry uses two grids.** The standalone simulator uses an icosahedral grid for geology, climate and ecosystems. Unreal renders terrain on a cube sphere. Map both grids to the same planetary surface coordinates so a river crosses a cube face boundary at the location predicted by the simulation, even when neighboring terrain tiles use different levels of detail.

**Geological history spans hundreds of millions of simulated years.** During initialization, use simplified models of plate motion, collisions and volcanic activity to form mountain ranges, ocean basins and supercontinents that later break apart. Model erosion, river formation and sediment deposition as the terrain changes. Use this history to shape mineral deposits and track when populations become geographically isolated.

Use the initial elevation and drainage maps as a starting point. Update them as disasters reshape the land.

**The crust has three-dimensional geology.** Use the planet’s history to place rock strata, mineral deposits, fossils and volcanic chambers throughout the crust. Generate detailed underground volumes on demand. Caves, underground rivers and aquifers follow regional rock and drainage patterns.

Use shared planetary coordinates and the same regional geology on both sides of a boundary. A cave that crosses into a neighboring region must connect at the same position and depth whichever side generates first.

**Climate is dynamic.** Simulate atmospheric circulation and ocean currents across the planet. Latitude, elevation, distance from the sea and prevailing winds shape regional temperatures and rainfall. Mountains can leave one side wet and the other in a rain shadow.

Use long-term climate patterns to guide vegetation. Seasons and weather change local conditions. A dry summer can turn a meadow brown without turning it into a desert.

**Water circulates continuously across the planet.** Track water as it evaporates, falls as rain or snow, collects in glaciers, infiltrates aquifers or flows through watersheds. Rainfall, groundwater discharge and seasonal melt feed rivers and lakes. Connect ocean circulation, salinity and tides to this cycle.

During play, floods can cover low ground and glaciers can advance or retreat. When a region changes resolution, preserve the total water held in the region across surface water, groundwater, ice and the atmosphere.

**Natural hazards** include storms, droughts, floods, wildfires, hurricanes, tornadoes, avalanches, earthquakes, volcanic eruptions and tsunamis.

**Disasters can permanently reshape the world during play.** Rivers can change course, mountains can collapse and eruptions can create islands or shift coastlines. Settlements and player creations can be destroyed, even on player-owned land. This applies to simulated hazards and does not give contributors permission to erase someone else’s work.

### Life and evolution

**Ecosystems evolve over generations.** Soil, light, moisture and temperature influence which plants thrive. Reproduction, competition, migration, predation and disease shape local populations. Inherited traits vary through mutation. Natural selection can lead isolated populations to diverge into distinct species.

**Plants evolve with their surroundings.** Inherited traits shape roots, branching patterns, reproduction and symbiotic relationships. Soil composition, moisture and nutrient availability influence which roots thrive. Branching affects how much sunlight reaches competitors below the canopy.

Seed dispersal and competition shape which species establish themselves after a forest fire. Decomposition returns nutrients to the soil. Track ecological succession as new growth changes the conditions for the next generation.

Reflect inherited traits in low-poly forms so players can recognize related species across regions. An island population might share its mainland relatives’ distinctive ears but develop a smaller build over many generations.

**Life starts from simple ancestors.** Where life arises, primitive digital organisms reproduce and pass traits to their descendants. How life first arises and whether it can spread between worlds remain open. Give evolution a set of anatomical building blocks for body plans, skeletons, limbs, organs and senses. A creature’s anatomy determines how it can move and perceive its surroundings.

**Evolution has no target species.** Players inhabit creatures that evolved on their planet. The generator neither steers a lineage toward horses nor introduces them afterward. A planet without horses is a valid outcome. The horse in the current prototype remains a reference for testing movement.

**Intelligence can evolve without a preset ceiling.** Creatures may learn from experience, communicate, cooperate and pass knowledge across generations. Tool use, language, settlements and technology may emerge through these behaviors. The simulation can produce multiple civilizations or none. It does not schedule milestones or generate stories to explain them.

**The planet has a history before players arrive.** Simulate millions of years of evolution across the generated geography. Carry surviving populations and their regional adaptations into the shared world. Preserve evidence of extinct lineages in the fossil record.

After players arrive, daylight, seasons, ecological changes and evolution advance at independent rates. The length of a day therefore does not determine how many generations pass in a population.

### Simulation and persistence

**The standalone simulator is written in C++.** Its core builds and runs without Unreal Engine. Python can support experiments, data analysis and visualization. One machine must be able to generate, save, resume and inspect a planet without launching the game. Unreal displays the world and forwards player actions to the simulator.

Keep regional simulation independent of where it runs. For example, a migrating herd must cross a region boundary exactly once and at the same simulation step whether both regions run on one machine or on separate machines. Start on one machine and measure performance before adding distributed execution.

**Planet generation is configurable.** At creation, choose simulation depth, a computing budget and a stopping condition. For example, a quick experiment might cover a short evolutionary period, while a long run might span millions of simulated years.

To keep results reproducible across machines, use simulated time or completed steps to define the target. If a wall-clock budget expires first, pause at a completed step and save progress so generation can resume.

**History is deterministic until players intervene.** With the same seed, simulation version and settings, two worlds at the same simulation time share the same geography, lineages and history until player influence differs. After that, their futures can diverge. The seed alone cannot recover a changed world.

**An empty world pauses.** When the last player disconnects, freeze every simulation clock across the planet. When the first player returns, resume from the same state without advancing time to account for the absence. If even one player remains online, distant regions continue to evolve.

**Simulation detail follows players.** Away from players, statistical models track environmental conditions and populations, including migration and extinction. Near players, simulate individual creatures, their interactions and local physics. Both scales share one history. When the last player leaves, carry local changes back into the regional model without counting individuals twice.

For example, if the last breeding pair leaves an island, returning to the island should not recreate that pair from the original seed.

As players approach a region, generate detailed slopes, stream banks, rocks and vegetation from the planetary map, shared seed and surface coordinates. A river crossing a region boundary must meet the same channel on both sides regardless of which side players visit first.

Preserve the order of player edits and disaster damage. If a flood destroys a bridge, reloading the region must leave it gone. If someone later rebuilds it, the replacement must survive reloading.

## Proposed first prototype

Generate a coarse elevation map of one planet in standalone C++ and inspect it with a Python globe viewer. Show coastlines, drainage basins and the simulation grid as optional layers. Select a river to follow its course across cell boundaries.

Run the same seed twice and compare elevation and drainage data. Check that water reaches an outlet or an inland basin and that rivers stay connected across grid boundaries. Then try a different seed to verify the geography changes. This prototype tests the planetary grid and drainage before adding deep geological history or evolution.

## How friends reach each other's creations

We chose **connected parcels** so friends can follow one another from the village to a player's creation without a menu or loading gate. A parcel is a stretch of land one player owns within the continuous world. Shared wilderness between parcels gives horses room to explore together.

The [rail playtest](module-map.md#rail-playtest) can test the journey in a single level before we settle the permanent layout. The key design question is how to keep trails connected when players reshape the land.

## Open collaboration

Anyone can build anywhere, including on another player's parcel and in the shared wilderness. A friend can add a restaurant beside your stable without an invitation. Parcel ownership identifies whose place you’re visiting. It gives no exclusive building rights.

Keep a history of changes so players can see what changed and roll edits back. Who can undo another player's work remains open.

## Players as developers

Every player can direct their AI agent to write game code, create assets and introduce new gameplay systems. A friend building a restaurant could invent a way for horses to take orders and serve hay, even if the game has no restaurant tools yet.

Agents follow the [same build and verification process](contributing.md#lets-build) as human contributors. Changes must pass the required checks before publication. The server remains responsible for shared outcomes during play.

## Try a visit

One friend builds a short forest course. A second horse starts at the gathering spot. Ask the builder to lead the visitor to the first jump without voice directions. Then let the visitor lead the way back.

Watch for moments when the pair lose sight of each other, cannot tell which trail to take or need permission to proceed. Check whether another horse can join halfway through.

Then have the owner move the first jump and reroute the path inside the parcel. Can the visitor still find the entrance from the shared trail and get back to the village?

Record observations here after the visit. Change the [roadmap](roadmap.md) only if the findings change what comes next.
