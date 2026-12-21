# Reincarnated as a Horse
## What players could see on the procedural planet

**Full planet, with the first ride highlighted.** Filter the [companion CSV](planet-inventory.csv) by Stage, then by Type or Start. Use the [GitHub issue index](backlog.md) for release order. The five inventory groups here classify artwork and systems. The first rideable region is release group 04, after the smaller Paddock experiments. The cart test can run in a field without waiting for generated terrain.

**Recommendation.** Generate the land and water, place reusable low-poly models according to the environment, and let players add distinctive landmarks. A hand-built valley gives great control over one view but repeats on a large planet. Pure procedural shapes cover the globe cheaply but make it harder to navigate by silhouette. The combination lets the geography surprise us while the same few shapes remain readable at a gallop.

### The first ride

From a grassy saddle, two riders see the red roof of a mill through a break in the pines. A pale trail bends along the stream. One branch crosses a timber span to a meadow. The other follows a raised gravel terrace to a shallow ford and rejoins the first. Looking back, the two tall firs at the saddle mark home. The whole loop should work in both directions without a minimap.

Pick a suitable temperate watershed from the simulation. Use the mill and crossing as shared test placements. Keep the main route clear, leave a dry retreat on each bank, and give two horses room to pass. If the bridge is lost, fresh broken ends and the high trail explain what happened and how to get back. The reference horse and constructed landmarks belong to the playtest. A wild planet can have neither.

**The first art order is 24 pieces.** Use two existing pieces, adapt 13 from Pine Valley, and model nine new silhouettes. This counts the reusable shapes below, excluding Naqeeb, effects, procedural surfaces, collision, UI and material variations. The silhouettes are the production units. Colours, snow, wetness, size and seasonal changes should usually come from parameters.

### Reading the inventory

- **1 Ride** covers the first playable region. **2 Surface** adds regional variety, weather, hazards and the sky. **3 Life and depth** covers evolved organisms and the underground. **4 Shared places** covers optional construction and social play. **5 Beyond** covers other worlds. These are suggested work groups, not dependencies on a single release.
- **Keep** means a usable source piece already exists. **Adapt** means a scene component, generator, material, design or prototype exists and needs work. **New** means a proposed addition. All still need placement and testing on the generated terrain.
- **Model** is one proposed source shape in the first batch. **Kit** groups related models or modules. **Geometry** is assembled by the renderer. **Recipe** combines existing pieces. A row may cover many visual variants. Do not price the number of rows as a mesh count.
- The current C++ simulation gives regional values. The Unreal globe is a miniature. It does not give a horse-scale height for each hoof, the width of a ford, or where to put a tree. Local generation should sample the same world coordinates at every border. Server-owned terrain changes, interactions and damage must agree for all players. Cosmetic wind, colour and small scatter can run on clients.

## 1. First ride

### The 24 low-poly pieces

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| M01 | 1 Ride | Canopy | Model | Adapt | Young narrow fir | Small clusters in canopy gaps. Short pointed crown. |
| M02 | 1 Ride | Canopy | Model | Adapt | Mature tiered fir | Main forest rhythm. Preserve sky gaps for backlighting. |
| M03 | 1 Ride | Canopy | Model | Adapt | Old asymmetric fir | A recognisable pair at the saddle. One exposed side. |
| M04 | 1 Ride | Canopy | Model | Adapt | Upright broadleaf | Bright foliage on moisture-rich lower slopes. |
| M05 | 1 Ride | Canopy | Model | Adapt | Wide forked broadleaf | A single shade tree at the fork. Keep the lower branches high. |
| M06 | 1 Ride | Ground cover | Model | Keep | Meadow grass tuft | Pine Valley Tuft. Bend near hooves and tint by moisture. |
| M07 | 1 Ride | Ground cover | Model | Adapt | Wildflower clump | Extract one clump from Foliage. Colour by family and season. |
| M08 | 1 Ride | Ground cover | Model | New | Low leafy shrub | Cluster at the forest edge. Keep below the rider's sight line. |
| M09 | 1 Ride | Ground cover | Model | New | Reed fan | Damp margins and quiet bends. Leave the ford entrance clear. |
| M10 | 1 Ride | Rock | Model | Adapt | Rounded river cobble | Use the Pine Valley bank stone recipe. Sink partly into gravel. |
| M11 | 1 Ride | Rock | Model | New | Flat water-worn slab | Low bank shelves. Broad top with a bevelled wet edge. |
| M12 | 1 Ride | Rock | Model | New | Split angular boulder | One fractured silhouette as a distant marker or rockfall block. |
| M13 | 1 Ride | Rock | Model | Adapt | Pebble patch | Batch a few existing bed pebbles. Cosmetic and non-blocking. |
| M14 | 1 Ride | Rock | Model | New | Faceted ledge section | Overlap along exposed slopes. Align broad planes to the strata. |
| M15 | 1 Ride | Deadwood | Model | New | Broken stump | Show the pale broken face. Also useful after a storm. |
| M16 | 1 Ride | Deadwood | Model | New | Fallen trunk | Rotate on the slope or use as driftwood. Avoid hidden collision. |
| M17 | 1 Ride | Crossing | Model | Adapt | Timber deck bay | Repeat to fit the span. Use a continuous smooth riding surface. |
| M18 | 1 Ride | Crossing | Model | Adapt | Side rail beam | Reuse for the fence beside the approach. |
| M19 | 1 Ride | Crossing | Model | Adapt | Capped timber post | Support the rails, lamp or sign. Leave clear space for two horses. |
| M20 | 1 Ride | Crossing | Model | New | Sloped bank abutment | Mirror at the far end. Close the height gap between path and deck. |
| M21 | 1 Ride | Crossing | Model | Adapt | Lantern head | Mount on M19. Warm at dusk and dark in daylight. |
| M22 | 1 Ride | Landmark | Model | Adapt | Red-roof mill tower | Extract from Valley. A recognisable silhouette above the bend. |
| M23 | 1 Ride | Landmark | Model | Keep | Four-sail rotor | Pine Valley Sails. Preserve the axle pivot and clear the rider. |
| M24 | 1 Ride | Landmark | Model | New | Carved direction board | Mount on M19 and rotate toward a safe crossing. Readable from either side. |

### What makes the pieces rideable

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| R01 | 1 Ride | World | System | Adapt | World entry and region selection | Extend TrailMenu's Play and Join. Keep the existing arena and Pine Valley available. |
| R02 | 1 Ride | World | System | New | World coordinates and streaming | Resolve seed, simulation step and direction on the sphere to stable local tiles. Keep the horizon loaded at a gallop. |
| R03 | 1 Ride | Terrain | Geometry | Adapt | Distant ridges and valleys | Extend the globe sampler to a ride-scale vista. Distant land must match the actual next region. |
| R04 | 1 Ride | Terrain | Geometry | New | Near ground, terraces, slopes, saddles and hollows | Add deterministic fine relief to the regional height field. Stitch different detail levels and cube edges. |
| R05 | 1 Ride | Terrain | System | New | Ride surface, collision and safe starts | Match visible slopes and water depth. Place both starts on dry reachable ground. Keep safe footing while tiles swap. |
| R06 | 1 Ride | Terrain | Material | Adapt | Meadow, dirt, gravel, wet silt and bare stone | Broad matte colours and faceted normals. Vary with slope, sediment and wetness. |
| R07 | 1 Ride | Water | Geometry | New | Stream centreline, bed, banks, bends and ford | Route from upstream to downstream cell across tile edges. A shallow bed must visibly connect both entry slopes. |
| R08 | 1 Ride | Water | Material | Adapt | Flowing water, depth tint, foam and sun glints | Adapt Stream and Current to the local direction and speed. Break foam around rocks. |
| R09 | 1 Ride | Water | System | New | Shoreline, water level and depth response | Connect the visible waterline, safe wading and splash thresholds. A deep channel needs a visible exit. |
| R10 | 1 Ride | Route | Geometry | Adapt | Pale dirt trail, worn shoulders, fork and return loop | Bend with contours. Keep the landing, bridge deck and next turn visible in both directions. |
| R11 | 1 Ride | Distribution | System | New | Stable tree, stone and ground-cover placement | Use world-space seed, slope, soil, moisture and canopy. Exclude trails, structures and active channels. |
| R12 | 1 Ride | Distribution | System | New | Distance detail and collision classes | Instance repeats, merge distant crowns, cull tiny plants. Block trunks and large rocks. Ignore flowers and pebbles. |
| R13 | 1 Ride | Crossing | System | Adapt | Shared bridge with intact, missing and rebuilt states | Expand the globe marker into an anchored physical span. Save placement, damage and replacement in order. Remove obsolete collision. |
| R14 | 1 Ride | Lighting | Material | Adapt | Sky, soft shadows, directional sun and horizon haze | Drive the sun from the local sky vector. Keep the horse's mane, legs and ground distinct in shadow. |
| R15 | 1 Ride | Motion | FX | Adapt | Wind, rustling crowns, moving grass, falling leaves and clouds | Adapt Pine Valley's wind controls to local terrain and weather. Anchor roots and trunks. |
| R16 | 1 Ride | Motion | FX | Adapt | Hoof dust, droplets and ripple rings | Reuse Puff, Droplet and Ring with local surface sampling. Switch exactly at the waterline. |
| R17 | 1 Ride | Rider | Rig | Keep | Naqeeb, skeleton, walk, trot, canter, gallop and jump | Use the existing horse as a scale and movement reference. Check the other rider's feet at a distance. |
| R18 | 1 Ride | Rider | System | Adapt | Chase camera and obstruction handling | Keep existing gait response. Prevent branches, cliffs and bridge posts from hiding the landing. |
| R19 | 1 Ride | Rider | UI | Adapt | Context prompt and multiplayer result | Show the available bridge action, who succeeded and why another attempt failed. Keep the centre of the screen clear. |
| R20 | 1 Ride | Sound | Audio | New | Hoof surfaces, water, bridge creak, wind and mill | Distinguish grass, gravel, wood and water. The stream should be audible before it comes into view. |
| R21 | 1 Ride | Test | UI | Adapt | Developer view of the sampled world | Show tile boundaries, height, downstream ID, water depth, seed, step and frame time. Keep hidden during ordinary play. |
| R22 | 1 Ride | Test | System | Adapt | Existing rail fixture and multiplayer probes | Use the standard rail temporarily to check clear sight lines, landing, blocking and network agreement. |

## 2. The full surface

### Landforms and rocks

Use elevation, local slope, plate history, uplift, erosion, sediment and downstream connections as inputs. Shape major features in the continuous surface. Reserve separate models for details that break the silhouette or require individual collision.

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| T01 | 2 Surface | Relief | Geometry | New | Plains, gently rolling hills, downs and upland plateaus | Preserve broad galloping space and occasional crests that reveal the next valley. |
| T02 | 2 Surface | Relief | Geometry | New | Ridge chains, peaks, spurs, passes and high saddles | Shape around uplift belts. Make the traversable saddle recognisable below the skyline. |
| T03 | 2 Surface | Relief | Geometry | New | Escarpments, stepped cliffs, terraces, benches and mesas | Expose alternating rock layers and clear routes around drops. |
| T04 | 2 Surface | Relief | Geometry | New | Ravines, slot canyons, gorges and gully networks | Cut along drainage. Deepen where flow is concentrated and rock permits. |
| T05 | 2 Surface | Relief | Geometry | New | Glacial bowls, hanging valleys, broad troughs and moraines | Use ice history where available. Give glacial valleys wide floors. |
| T06 | 2 Surface | Relief | Geometry | New | Fault scarps, rifts, uplifted blocks and subsided basins | Rebuild affected terrain and collision together after permanent changes. |
| T07 | 2 Surface | Relief | Geometry | New | Volcanic cone, caldera, crater rim, lava dome and shield slopes | Cluster around active geology. Retain older eroded slopes. |
| T08 | 2 Surface | Relief | Geometry | New | Sand sheets, crescent dunes, long dunes and blowouts | Align to prevailing wind and sand supply. Keep leeward slopes steeper. |
| T09 | 2 Surface | Relief | Geometry | New | Dry lake bed, salt pan, sinkhole and shallow playa | Closed basins that can fill temporarily. Distinguish salt crust from snow. |
| T10 | 2 Surface | Relief | Geometry | New | Headland, cove, peninsula, island, spit and barrier beach | Intersect topography with sea level. Use one coastline for all detail levels. |
| T11 | 2 Surface | Relief | Geometry | New | Alluvial fan, floodplain, river terrace and natural levee | Place deposits below a steep outlet or beside a meandering channel. |
| T12 | 2 Surface | Relief | Geometry | New | Shelf, shoal, reef base, seabed slope and trench | Shallow silhouettes must match the colour and depth of coastal water. |
| T13 | 2 Surface | Stone | Kit | New | Blocky granite, rounded granite, balancing stone and tor | Resistant outcrops on exposed ridges. Use large planes at a distance. |
| T14 | 2 Surface | Stone | Kit | New | Layered sandstone, red ledge, hoodoo and natural arch | Wind-cut and water-cut formations. Provide passage under a large arch. |
| T15 | 2 Surface | Stone | Kit | New | Limestone spire, karst pillar, pitted slab and overhang | Soluble rock belts. Relate entrances to the underground field. |
| T16 | 2 Surface | Stone | Kit | New | Basalt column cluster, dark lava block, clinker and pumice | Break up young flows, volcanic coasts and cooling margins. |
| T17 | 2 Surface | Stone | Kit | New | Shale plates, slate chips, scree fan and talus blocks | Foot of cliffs and frost-shattered slopes. Group chips in patches. |
| T18 | 2 Surface | Stone | Kit | Adapt | Rounded beach shingle, gravel bars, glacial erratic and beach stack | Vary M10–M14 by local rock type and transport history. |
| T19 | 2 Surface | Soil | Material | New | Loam, clay, dark peat, sand, chalk, gravel, bedrock and ash | Expose a small local palette determined by geology, vegetation and moisture. |
| T20 | 2 Surface | Soil | Material | New | Cracked mud, damp edges, wind ripples, leaf litter, moss and lichen | Apply selectively near the camera. Keep the main land colour readable. |

### Water and ice

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| W01 | 2 Surface | Fresh water | Geometry | New | Seep, spring pool, rill and headwater | Emerge where groundwater reaches the surface. Taper the source into the stream. |
| W02 | 2 Surface | Fresh water | Geometry | New | Tributary, confluence, braided reach and meander | Merge water levels at junctions. Maintain a single channel across cell boundaries. |
| W03 | 2 Surface | Fresh water | Geometry | New | Whitewater chute, rapids, cascade, waterfall and plunge pool | Drop where the bed steepens. Add local spray and turbulent foam. |
| W04 | 2 Surface | Fresh water | Geometry | New | Pond, lake, oxbow, reservoir-like basin and seasonal pool | Fill from the low point. Add a spillway only where there is a valid outlet. |
| W05 | 2 Surface | Fresh water | Geometry | New | Cutbank, inside sandbar, exposed roots, abandoned channel and dry wash | Show old courses after rerouting. Wet silt gradually dries and recolonises. |
| W06 | 2 Surface | Wetland | Geometry | New | Bog, fen, marsh pool, reed island and flooded meadow | Use persistent saturation, shallow slope and the water table. Provide firm raised edges. |
| W07 | 2 Surface | Coast | Geometry | New | Delta fingers, distributary channels, estuary and tidal lagoon | Transition from river flow to coastal water. Sediment controls bar placement. |
| W08 | 2 Surface | Coast | Geometry | New | Tidal creek, rock pool, mudflat and intertidal shelf | Wet and dry transitions follow the shared tide. Preserve a high return route. |
| W09 | 2 Surface | Coast | Material | New | Sea surface, nearshore shallows, wave crests, breakers and foam line | Respond to wind, depth, currents and tide. Avoid transparent layers over the entire ocean. |
| W10 | 2 Surface | Coast | Kit | New | Driftwood fork, kelp strand, shell patch, barnacle band and tide wrack | Cluster along the high-water line and the lee of rocks. |
| W11 | 2 Surface | Ice | Geometry | New | Glacier tongue, ice shelf, serac, crevasse and meltwater outlet | Grow and retreat with long-term ice mass. Make deep gaps evident. |
| W12 | 2 Surface | Ice | Kit | New | Iceberg, broken floe, blue ice block and icicle skirt | Coasts and freezing spillways. Small shards remain cosmetic. |
| W13 | 2 Surface | Ice | Material | New | Frost, frozen pond, slush, shore ice and thaw cracks | Distinguish safe solid ice from moving water. Visible state must agree with traversal. |
| W14 | 2 Surface | Water motion | FX | Adapt | Ripples, eddies, wake, splash fan, waterfall mist and foam strands | Orient to velocity, impact and bank shape. Scale from the small Pine Valley effects. |
| W15 | 2 Surface | Water motion | Audio | New | Spring trickle, riffle, rapids, falls, surf, ice crack and rain on water | Blend by distance and flow. Let a hidden waterfall announce itself. |

### Plant forms and growth

Use these names as familiar silhouette references. A lineage might have a willow-like crown without being an Earth willow. Use roots, branching, moisture, soil, elevation, light and inherited features to build related local forms. Scorched bark and autumn leaves can often share a mesh with the healthy version. A fallen trunk needs its own silhouette.

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| P01 | 2 Surface | Tree parts | Kit | Adapt | Straight, tapered, forked, twisted and leaning trunks | Mix with a few consistent crown families. Place the pivot at ground contact. |
| P02 | 2 Surface | Tree parts | Kit | New | Exposed roots, buttresses, prop roots, root ball and cut root fan | Show on eroded banks, wet deltas and uprooted trees. |
| P03 | 2 Surface | Tree parts | Kit | Adapt | Branch fork, tier, bough, twig fan, leafy clump and bare tip | Connect branch count and canopy spread to inherited traits. |
| P04 | 2 Surface | Woodland | Kit | Adapt | Fir, spruce, high-crowned pine, larch and bent treeline forms | Vary needle palettes, lower branch height and snow load. |
| P05 | 2 Surface | Woodland | Kit | Adapt | Round oak-like, slender birch-like, columnar and spreading crowns | Wet valleys and seasonal forest. Share a bare winter branch structure. |
| P06 | 2 Surface | Woodland | Kit | New | Weeping willow-like, coppiced and flood-tolerant trees | River margins and quiet floodplains. Let limbs show the current direction. |
| P07 | 2 Surface | Tropical | Kit | New | Emergent tree, layered canopy, broad leaves, tree fern and hanging vine | Warm wet forest. Break canopy at rivers, falls and large gaps. |
| P08 | 2 Surface | Tropical | Kit | New | Fan palm, feather palm, leaning coastal palm and mangrove | Separate salt-tolerant fringe from inland freshwater oasis. |
| P09 | 2 Surface | Dryland | Kit | New | Flat-topped thorn tree, swollen trunk, thorn scrub and tufted dry grass | Widely spaced silhouettes shaped by grazing and seasonal water. |
| P10 | 2 Surface | Dryland | Kit | New | Column cactus, paddle succulent, ground rosette and spiky shrub | Sparse warm dry sites when the local lineage supports that form. |
| P11 | 2 Surface | Ground cover | Kit | Adapt | Short turf, tall bunchgrass, seed heads, sedge and pale dry stalks | Height follows grazing and water. Use colour to show a dry season. |
| P12 | 2 Surface | Ground cover | Kit | New | Cushion plant, dwarf shrub, heath, lichen mat and alpine flower | Low wind-resistant cover above the forest limit. |
| P13 | 2 Surface | Ground cover | Kit | New | Fern, bracken, moss pad, ivy, berry bush and thorn thicket | Damp shade or exposed woodland edge. Keep the trail channel open. |
| P14 | 2 Surface | Ground cover | Kit | Adapt | Broad flower, flower spike, bell cluster, low blossom and seed pod | Consistent petal shape within a family. Stagger flowering by season. |
| P15 | 2 Surface | Wetland | Kit | New | Rush, cattail, reed plume, water lily, floating leaf and duckweed | Bands by water depth. Keep fast water open. |
| P16 | 2 Surface | Marine | Kit | New | Seagrass, ribbon kelp, branching algae, reef fan and sponge colony | Match light, salinity and current. Use only where life exists. |
| P17 | 2 Surface | Decay | Kit | New | Shelf fungus, cap cluster, rotting log, hollow snag and nurse stump | Deadwood and nutrient-rich shade. Return to bare soil as decay progresses. |
| P18 | 2 Surface | Succession | Kit | Adapt | Seedling, sapling, adult, old crown, dead crown, charred snag and resprout | Reuse a common family silhouette. Old growth returns over generations. |
| P19 | 2 Surface | Succession | Material | New | Bud, summer leaf, drought brown, autumn, frost, ash and fresh growth | Short weather changes appearance. Persistent climate changes eligibility. |
| P20 | 2 Surface | Dispersal | FX | Adapt | Falling leaves, pollen, drifting seed, blossom fragments and spores | Small local effects only during the relevant life stage. |

### Biomes assembled from the same library

These are placement recipes. A region can blend several. Keep a recognisable silhouette in each one so a player can describe the route to a friend.

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| B01 | 2 Surface | Temperate | Recipe | Adapt | Pine valley and flower meadow | Dark fir gaps, pale track, low flowers and bright gravel bend. First ride reference. |
| B02 | 2 Surface | Temperate | Recipe | New | Mixed forest and woodland clearing | Tall light trunks, spreading crowns, ferns and sunlit openings. |
| B03 | 2 Surface | Temperate | Recipe | New | Prairie, rolling steppe and dry grassland | Wind lanes, seed heads, low ridges and one distant split rock. |
| B04 | 2 Surface | Temperate | Recipe | New | Riverside woodland and flood meadow | Drooping crowns, carved bank, oxbow and damp high-water stripe. |
| B05 | 2 Surface | Temperate | Recipe | New | Mediterranean hillside and scrub coast | Pale ledges, gnarled trees, dark scrub and dry ravines. |
| B06 | 2 Surface | Wet | Recipe | New | Freshwater marsh, swamp and peat bog | Reeds, hummocks, dark pools, fallen timber and raised hummock paths. |
| B07 | 2 Surface | Wet | Recipe | New | Salt marsh and estuary | Reed islands, low tidal channels and exposed mud. Optional boardwalk and heron marker. |
| B08 | 2 Surface | Coast | Recipe | New | Curved sandy beach and tidal flats | Dune grass, wrack line, exposed shoal and a high route around the headland. |
| B09 | 2 Surface | Coast | Recipe | New | Rocky fjord and sea cliffs | Stepped shelves, narrow inlet, wave notch and offshore stack. |
| B10 | 2 Surface | Coast | Recipe | New | Tropical island, lagoon and reef | Pale shelf, mangrove fringe, leaning palms and visible reef edge. |
| B11 | 2 Surface | Warm | Recipe | New | Rainforest and cloud forest | Buttress roots, lianas, mist, fallen giants and occasional high canopy windows. |
| B12 | 2 Surface | Warm | Recipe | New | Savanna and seasonal woodland | Open grass, umbrella trees, dry stream and a shrinking water hole. |
| B13 | 2 Surface | Dry | Recipe | New | Dune desert and oasis | Bare ridges, split rock, spring pool and a compact ring of vegetation. |
| B14 | 2 Surface | Dry | Recipe | New | Stone desert, badlands and salt basin | Layered mesas, branching gullies, sparse rosettes and cracked white flats. |
| B15 | 2 Surface | Cold | Recipe | New | Boreal forest and subalpine lake | Dark narrow spires, boulders, still water and patches of late snow. |
| B16 | 2 Surface | Cold | Recipe | New | Alpine pass and high meadow | Switchbacks below stepped rock, dwarf shrubs and snow bowls. Optional red refuge. |
| B17 | 2 Surface | Cold | Recipe | New | Tundra and polar desert | Low cushions, pools, patterned ground, bare stone and long sight lines. |
| B18 | 2 Surface | Cold | Recipe | New | Ice cap, glacier and frozen shore | Blue fractures, moraines, meltwater, floes and a grounded ice edge. |
| B19 | 2 Surface | Volcanic | Recipe | New | Lava field, caldera and geothermal basin | Ash plain, columnar outcrop, dark flow fronts, mineral pools and steam vents. |
| B20 | 2 Surface | Recovery | Recipe | New | Burn scar, landslide and recovering forest | Retain surviving trees, a visible scar, pioneer grasses and returning saplings. |

### Sky, seasons and hazards

Show an approach cue, an active event and a readable aftermath. Only change the shared physical world when the simulator or a player action has actually changed it. The current hazard events are simplified. A regional storm track, detailed flood level or warning time may require additional data.

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| S01 | 2 Surface | Sky | Material | Adapt | Sunrise, noon, sunset, twilight, night and polar light | Local solar angle and seasonal sunlight drive colour and shadow length. |
| S02 | 2 Surface | Sky | Geometry | New | Sun disc, moon disc, phases, star field and silhouettes of nearby bodies | Use local orbital directions. Keep scale legible at normal camera distance. |
| S03 | 2 Surface | Sky | FX | New | Eclipse shadow, dim sky, corona and restored light | Enable with actual alignment. Give the terrain the same change in light. |
| S04 | 2 Surface | Sky | Kit | Adapt | Fair-weather cloud, low stratus, layered bank and thunderhead | Combine faceted cloud pieces at several distances. Preserve the skyline. |
| S05 | 2 Surface | Air | FX | New | Valley mist, sea fog, haze, blowing sand and spindrift | Vary by moisture, temperature, wind and altitude. Keep near silhouettes readable. |
| S06 | 2 Surface | Air | FX | New | Drizzle, rain shafts, downpour, hail and surface impacts | Local precipitation feeds wet surfaces. Fade under cover. |
| S07 | 2 Surface | Air | FX | New | Snowflakes, flurry, blizzard and wind streaks | Match snow to temperature and wind. Drift against solid objects. |
| S08 | 2 Surface | Season | Material | New | Puddles, mud, water stains, grass colour and damp bark | React quickly to rain and slowly to drought. Let low ground stay wet longest. |
| S09 | 2 Surface | Season | Geometry | New | Snow cap, drift, cornice, thaw patch and melt channel | Use overlays for shallow coverage and terrain displacement for deep deposits. |
| S10 | 2 Surface | Tracks | Material | New | Hoofprints, pawprints, wheel ruts and disturbed snow | Record direction on the correct surface. Wash out in rain or reset on thaw. |
| S11 | 2 Surface | Sound | Audio | New | Wind in crowns, rain on timber, distant thunder, gusts and whiteout | Spatialise approaching weather and shelter. Maintain audible hoof rhythm. |
| H01 | 2 Surface | Water hazards | FX | New | Rising river, flood edge, debris line and silt stain | Inundate connected low ground. Leave a clearly marked retreat and displaced debris. |
| H02 | 2 Surface | Water hazards | FX | New | Drought, receding pond, dust plume and exposed bed | Show the last waterline and stressed vegetation before changing long-term cover. |
| H03 | 2 Surface | Water hazards | FX | New | Storm surge, tsunami front, inundation and retreat | Use coastal depth and shared flood extent. Leave wrack, snapped timber and wet ground. |
| H04 | 2 Surface | Wind hazards | FX | New | Thunderstorm, lightning fork, flash and strike scar | Local lightning cues, distant rumble and a scorched impact when the event warrants it. |
| H05 | 2 Surface | Wind hazards | FX | New | Hurricane cloud wall, driven spray and bent canopy | Coast-wide wind response, damaged branches and high-water debris. |
| H06 | 2 Surface | Wind hazards | FX | New | Tornado funnel, ground dust and debris spiral | Keep the damaging path consistent with the visible funnel and fallen objects. |
| H07 | 2 Surface | Fire | FX | New | Fire front, smoke column, sparks, embers and cooling ash | Driven by fuel and moisture. Replace burned vegetation with P18 recovery stages. |
| H08 | 2 Surface | Mass movement | FX | New | Avalanche slab, snow cloud, buried trees and runout pile | Follow steep snow-loaded ground into a deposit below. |
| H09 | 2 Surface | Mass movement | Geometry | New | Quake offset, fissure, landslide, rockfall and blocked reach | Rebuild terrain and drainage. Show exposed rock and the abandoned watercourse. |
| H10 | 2 Surface | Volcano | FX | New | Ash column, glowing vent, lava front, cooling crust and steam | New land persists after the glow fades. Water and coastline follow changed elevation. |
| H11 | 2 Surface | Damage | Kit | New | Broken deck end, snapped post, fallen wall, torn roof and charred timber | Match the last authoritative damage or repair. Rubble must not block a rebuilt crossing. |
| H12 | 2 Surface | Sound | Audio | New | Fire crackle, rolling rocks, rushing water, fracture and low volcanic rumble | Localise the event and fade to the new ambient sound after it passes. |

## 3. Below ground and living populations

### Underground

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| U01 | 3 Life and depth | Crust | Geometry | Adapt | Soil cap, sediment bands, tilted layers, fault seams and bedrock | Extend the existing depth sampler. Exposed cuts must agree with cores from the same location. |
| U02 | 3 Life and depth | Crust | Kit | New | Mineral vein, ore fleck, geode, crystal pocket and surface outcrop | Use mineral concentration and host rock. Mineral identity needs a richer model. |
| U03 | 3 Life and depth | Crust | Kit | New | Fossil imprint, shell bed, leaf print, bone fragment and embedded skeleton | Fossil density controls likelihood. Specific ancestry needs a lineage record. |
| U04 | 3 Life and depth | Cave | Geometry | New | Cave mouth, sinkhole throat, skylight, tunnel, chamber and vertical shaft | Sample the same volume from either tile. Share cave openings, collision and depth. |
| U05 | 3 Life and depth | Cave | Kit | New | Stalactite, stalagmite, column, flowstone and rock curtain | Damp limestone passages. Keep adequate overhead clearance on the main path. |
| U06 | 3 Life and depth | Cave | Kit | New | Rubble fan, ceiling slab, root curtain, fungus mat and cave moss | Fresh collapse or damp light shaft. Use light-dependent growth near entrances. |
| U07 | 3 Life and depth | Cave water | Geometry | New | Drip line, cave stream, sump, flooded passage, underground lake and spring exit | Aquifer height and drainage guide where water emerges. Connect across region boundaries. |
| U08 | 3 Life and depth | Geothermal | Kit | New | Lava tube, magma chamber, heat vent, geyser cone and mineral terrace | Volcanic zones and hot groundwater. Use glow and steam sparingly. |
| U09 | 3 Life and depth | Cave light | FX | New | Light shaft, dust motes, reflected water, drip rings and heat shimmer | Ease exposure at an entrance so terrain remains legible in both directions. |
| U10 | 3 Life and depth | Cave sound | Audio | New | Echo, drip, underground flow and vent hiss | Distinguish an open chamber from a narrow passage. |

### Evolving life

Prepare a small set of compatible parts and movement rigs. Start with readable grazer and predator stand-ins. Introduce further body plans when the simulation can support them. Familiar animals are shape references or optional social characters. No species has to exist in every world.

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| L01 | 3 Life and depth | Origins | Material | New | Microbial film, floating bloom, colony mat and mineral stain | Show populations at collective scale. Reserve individual organisms for close inspection. |
| L02 | 3 Life and depth | Body | Kit | New | Body core, spine segments, shoulder, pelvis, neck and head sockets | Support compact, long, segmented and tall forms from inherited proportions. |
| L03 | 3 Life and depth | Body | Kit | New | Forelimb, hindlimb, joint, hoof, padded foot, claw and webbing | Match support and movement to terrain. Feet must contact the visible ground. |
| L04 | 3 Life and depth | Body | Kit | New | Wing, flight membrane, fin, flipper, flexible tail and rudder | Use only with a compatible rig and movement ability. |
| L05 | 3 Life and depth | Body | Kit | New | Eye groups, ears, antennae, whiskers and sensory crest | Give relatives a shared identifying shape across habitats. |
| L06 | 3 Life and depth | Body | Kit | New | Muzzle, jaw, beak, teeth, feeding tube and filtering fringe | Tie a feeding silhouette to a supported diet. |
| L07 | 3 Life and depth | Body | Kit | New | Horn, shell, plate, spine, frill, mane and fur clump | Reserve the strongest silhouette changes for inherited family traits. |
| L08 | 3 Life and depth | Body | Material | New | Coat, scales, feather groups, pattern patches and seasonal colour | Vary age, health and relatedness. Avoid arbitrary per-spawn species changes. |
| L09 | 3 Life and depth | Movement | Rig | New | Grazing quadruped and pursuing predator | Idle, feed, turn, travel, flee, chase, rest and react. Prototype with simple forms. |
| L10 | 3 Life and depth | Movement | Rig | Adapt | Perching, flapping, soaring and landing flyer | Existing Pine Valley Birds can stand in at distance. Nearby creatures need their own motion. |
| L11 | 3 Life and depth | Movement | Rig | New | Swimmer, shoal, breaching body and amphibious walker | Follow real water depth and current. Keep dry channels free of swimming creatures. |
| L12 | 3 Life and depth | Movement | Rig | New | Crawler, slitherer, burrower, insect and small pollinator | Simplify distant motion into a group. Activate detailed contact near players. |
| L13 | 3 Life and depth | History | Kit | New | Egg, nest, burrow, den, moult, bones, tracks and feeding marks | Evidence of actual occupancy. Let traces outlast a migrating group for a while. |
| L14 | 3 Life and depth | History | System | New | Juvenile, adult, elder, injured and extinct population states | Match regional counts when switching scales. Never recreate a vanished breeding pair from decoration. |
| L15 | 3 Life and depth | Behaviour | Audio | New | Calls, footsteps, wingbeats, feeding and alarm sounds | Reuse a call motif within a lineage. Keep changes tied to observed behaviour. |
| L16 | 3 Life and depth | Behaviour | Kit | New | Manipulator, carried tool, tool marks, shelter and communal cache | Conditional on actual learned behaviour and evidence of construction. No scripted civilisation milestone. |

## 4. Shared places and player objects

Treat these as optional authored or player-built sets. The same physical site may start empty. A settlement appears only after something places it. Keep a route back to the shared wilderness when a player moves a structure.

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| V01 | 4 Shared places | Construction | Kit | New | Foundation, pier, step, ramp, floor, beam, corner and wall panel | Snap to a common scale. Test doorway height and turning space with Naqeeb. |
| V02 | 4 Shared places | Construction | Kit | Adapt | Gable, ridge cap, roof panel, chimney, shutter, window and wide door | Extract cabin details and add hinged parts. Share roofs among settlement buildings. |
| V03 | 4 Shared places | Construction | Kit | Adapt | Straight fence, corner, end cap, paddock gate, hinge and latch | Start from M18–M19. Test opening and closing around a second horse. |
| V04 | 4 Shared places | Construction | Kit | New | Dry-stone wall, retaining wall, arch, culvert and stone bridge | Fit foundations to slopes and leave flow openings beneath crossings. |
| V05 | 4 Shared places | Construction | Kit | New | Boardwalk bay, bend, raised dock, piling, rope rail and mooring post | Marsh crossing or shore access. Include a shallow bank to recover from a missed turn. |
| V06 | 4 Shared places | Construction | Kit | New | Drawbridge leaf, axle, counterweight, chains and lever | The moving deck, clearance and actual collision share one state. |
| V07 | 4 Shared places | Village | Recipe | Adapt | Alpine cabin, mill, red mountain refuge and village gatehouse | Vary rooflines and place one clear landmark above the approach. |
| V08 | 4 Shared places | Village | Kit | New | Stable, stall divider, hayloft, barn, paddock shelter and tack rail | Horse-scale circulation, low nose-height interactions and a wide gathering space. |
| V09 | 4 Shared places | Village | Kit | New | Well, bucket, crank, trough, water surface and hitching post | Meeting point at a fork. Expose full, low, empty and refilling states. |
| V10 | 4 Shared places | Village | Kit | New | Dinner bell, yoke, clapper, rope and bell frame | One obvious moving part near nose height. A late joiner sees it at rest after a ring. |
| V11 | 4 Shared places | Village | Kit | New | Market canopy, produce stall, counter, display tray, crate, sack, barrel and basket | Show stock changing hands through full and empty shelves. |
| V12 | 4 Shared places | Village | Kit | New | Hay restaurant, serving hatch, low table, feed bowl, menu board and two hay dishes | Make seating and service reachable by horses. Distinguish the two kinds of hay by shape. |
| V13 | 4 Shared places | Farm | Kit | New | Orchard row, fruiting crown, blossom, fallen apple and picking basket | Plant on cultivated land. Use the same tree skeleton from bud to harvest. |
| V14 | 4 Shared places | Farm | Kit | New | Furrow, carrot seed, sprout, leaf crown, carrot, grain, sheaf and hay bale | Tie visible planting, watering and harvest stages to the saved plot. |
| V15 | 4 Shared places | Farm | Kit | New | Hay cart, wheel, axle, hitch, harness and detachable load | Match the hitch pivot to the horse. Park safely on release. |
| V16 | 4 Shared places | Wayfinding | Kit | Adapt | Fingerpost, trail blaze, guide pole, mile stone, parcel sign and weather vane | Reuse M19, M21 and M24. Prefer recognisable shapes to text at speed. |
| V17 | 4 Shared places | Wayfinding | Kit | New | Heron statue, stranded skiff, beached oar, rock cairn and windsock | Distinct optional landmarks for marsh, tidal flats and high passes. |
| V18 | 4 Shared places | Course | Kit | Adapt | Jump rail, standards, cup supports, flags, cones and ground poles | Keep the tested rail dimensions and collision. The decorative pieces must not change jump difficulty. |
| V19 | 4 Shared places | Course | Kit | New | Start arch, numbered checkpoint, finish gate, relay ribbon and lap board | Make direction readable from both lanes. Clearly distinguish a scored jump from a miss. |
| V20 | 4 Shared places | Social | Kit | New | Picnic blanket, snack basket, place setting, dance floor, ribbon rack and hats | Optional gathering props. Show occupied, claimed and available states. |
| V21 | 4 Shared places | Social | Rig | New | Foal companion, goat critic and horse accessories | Specific playtest characters only. Keep them separate from the planet's evolutionary record. |
| V22 | 4 Shared places | Social | Kit | New | Ballot box, notice board, booth, ticket, receipt, delivery box and reward hat | Optional village experiments. Reuse the booth for a vote, speed trap or carrot bank. |

### The front end beyond the chase camera

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| F01 | 2 Surface | Atlas | UI | Adapt | World browser, seed, world age, generation progress, pause and resume | Show the authoritative version and saved state. Keep generation settings separate from joining friends. |
| F02 | 2 Surface | Atlas | UI | Adapt | Orbit globe, regional map, trail close-up and return to rider | Preserve the selected coordinate and bearing across scales. Keep undiscovered detail optional. |
| F03 | 2 Surface | Atlas | UI | Adapt | Coast, drainage, basin, plate, rainfall, temperature, daylight and life layers | Reuse the field atlas concepts. Select one reach to follow its outlet. Put technical layers behind inspection controls. |
| F04 | 2 Surface | Atlas | UI | New | Local wind, tide, cloud, snow, flood and crossing indicators | Use only when data supports them. Show the path and physical cues first. |
| F05 | 2 Surface | Accessibility | UI | Adapt | Captions, high contrast, shape-coded signs, camera motion and foliage options | Preserve readable trails and moving hazards at reduced quality. |
| F06 | 3 Life and depth | Field guide | UI | New | Plant and creature silhouette, lineage tree, traits, range and fossil record | Distinguish observations, reconstructed ancestry and speculative chemistry. |
| F07 | 3 Life and depth | Field guide | UI | Adapt | Rock core, geological cross-section and cave depth view | Display layers, groundwater, ore and fossils from the sampled location. |
| F08 | 4 Shared places | Multiplayer | UI | Adapt | Friend list, meeting marker, optional names, parcel welcome and reconnect | Use the existing session menu. Keep the owner's name distinct from building permissions. |
| F09 | 4 Shared places | Building | UI | New | Object palette, placement ghost, rotation, snap, valid and blocked states | Preview an exact footprint. Explain rejection by slope, obstruction or conflicting edit. |
| F10 | 4 Shared places | Building | UI | New | Construction and damage history, inspection, repair and undo preview | Separate player edits from disasters. Show only operations allowed by the server. |
| F11 | 4 Shared places | Course | UI | New | Readiness, jump result, lap progress and finish order | Small shared feedback near the edge of the view. Leave the landing visible. |
| F12 | 4 Shared places | Gathering | Audio | New | Bell ring, latch, creak, splash, sail clack, cart wheels and serving sounds | Emit once per accepted action. Use sound to help a rider find the clearing. |

## 5. Other worlds, if they become destinations

The home sky needs visible celestial bodies early. Detailed surfaces elsewhere can wait until there is a way to inspect or visit them. Reuse the home planet library wherever gravity, atmosphere and chemistry allow it.

| ID | Stage | Group | Type | Start | Asset or system | Placement and states |
|---|---|---|---|---|---|---|
| O01 | 5 Beyond | Space | UI | New | System view, orbital paths, time control and body comparison | Show parent body, gravity, atmosphere, temperatures and separate surface and subsurface habitats. |
| O02 | 5 Beyond | Space | Kit | New | Star sphere, planet shell, moon shell, atmosphere rim and asteroid fragments | Place from the orbital model. Exaggerate icon size only in an explicitly diagrammatic view. |
| O03 | 5 Beyond | Space | Material | New | Giant planet bands, vortices, cloud decks and haze | Keep gas giants atmospheric. Do not give them a walkable rock crust. |
| O04 | 5 Beyond | Space | Recipe | New | Barren moon, impact basins, ejecta rays and regolith | Exposed rock, hard shadows and no terrestrial vegetation or weather without supporting conditions. |
| O05 | 5 Beyond | Space | Recipe | New | Ice moon, pressure ridges, fractures, plumes and concealed ocean | Reuse W11–W13. Distinguish frozen surface conditions from subsurface warmth. |
| O06 | 5 Beyond | Space | Recipe | New | Ocean planet, submerged shelf, isolated islets and deep vents | Reuse waves and seabed. Show emergent land only when the height field supports it. |
| O07 | 5 Beyond | Space | Recipe | New | Volcanic planet, incandescent crust, lava seas and gas plumes | Reuse T07, T16 and H10 with different heat and atmosphere settings. |
| O08 | 5 Beyond | Space | Kit | New | Speculative microbial mats, branching colonies, floaters and vent life | Only if an independent population exists. Keep the chemistry model explicit in the field guide. |

## How to tell the first region is working

1. Two riders start on the saddle and independently find the mill, the water and a way home. They can pass one another without obscuring the next turn. The horse's ears, mane and gait stay readable against the horizon.
2. Ride across a tile seam and approach it from the other side. Rocks, tree roots, the waterline, the centre of the channel and hoof collision agree. Repeat at a detail transition.
3. Revisit seed 73 at simulation depth 4, before and after steps 874 and 875. The quake lowers cell 1496 by 550 m. The path downstream of cell 384 turns into the new basin. A regional rendering should show the changed drainage and the old channel. This is a controlled hydrology test, independent of the temperate art test.
4. Remove or lose a crossing, join late, rebuild, restart. Everyone sees the same deck, approaches and collision. A temporary effect may disappear. A saved change may not.
5. Check the busiest bend from the gameplay camera with two riders. After warm-up capture at least 20 seconds and check every consecutive group of 80 frames against the project's 1,000 ms limit. The previous arena globe benchmark cannot establish this region's performance.

## Where to look in the project

- `Tools/PineValley/model.py` builds the original Valley, Grove and Foliage batches. Extract the primitive recipes for the reusable library. `Tools/PineValley/import_scene.py` and `Source/HorseGame/Features/PineValley/` show materials, animation and effects.
- `Content/Features/RideNaqeeb/`, `Art/Naqeeb-Diorama.blend` and `Source/HorseGame/Features/RideNaqeeb/` are the scale, rig and movement references.
- `Source/HorseGame/Features/Planet/` and `Tools/Planet/README.md` describe current simulation fields, the globe and their limits. `Source/HorseGame/Features/TrailMenu/` provides the session menu.
- `docs/game-design.md`, `docs/world-slices.md`, `docs/roadmap.md` and `docs/vision.md` separate physical generation from optional social experiments. `Art/References/PolyZ/index.html` is a reference board only.
