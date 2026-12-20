# Pick a playable slice

Use these ideas when someone asks for inspiration or wants to build an object, a biome or a rule. Each row is an independent experiment. Pick one, keep the first version small and use the last column as the playtest. A contributor can also bring an idea from outside this list.

**Start tonight.** One friend makes a bell ring. Another makes a trail ending at a post. A third makes a race between two markers. All three can test alone. Later, place the bell at the post and use it to start the race. The bell announces a ring. The race decides whether the riders are ready.

Before editing, read [Build a slice](slices.md). For a first implementation, keep test props, temporary items and timers inside the slice. Test with two clients. For every change to shared state, check what a late arrival sees.

## World objects

Give the object one useful action. Pick a clear resting state and a way to reset it.

| Slice | Smallest playable version | Check with a friend |
| --- | --- | --- |
| Dinner bell | Ring a fixed bell within nose reach. Give it a short cooldown. | Two simultaneous nudges produce one ring. A late arrival hears silence. |
| Pasture gate | Push one hinged gate open for a friend. | Both see the same opening. Closing waits until the horse in the way leaves. |
| Water trough | Drink the last portion from a trough that refills on a timer. | Only one horse gets the last drink. Both see the water return. |
| Hay cart | Hitch a cart, pull it around a cone and release it. | Only one horse can pull it. Disconnecting frees the hitch. |
| Signpost | Rotate an arrow toward one of three trails. | A friend arriving later sees the same direction. Distant nudges fail. |
| Drawbridge | Lower a bridge across a short ditch from a lever. | Both can cross on the lowered deck. Neither can walk on the raised deck. |

## Biomes

Build a short route in a [separate level](slices.md#build-a-separate-level) with two starts, one unmistakable landmark and a way back. Use the [environment references](../AGENTS.md#environment-references) to check silhouettes, sight lines and terrain from the chase camera. Test one turn at a gallop without voice directions.

| Slice | Route and interaction | Check with a friend |
| --- | --- | --- |
| Pine valley | Follow a pale track through a gap in the trees to a clearing. | The second rider can find the jump and see the landing before takeoff. |
| Salt marsh | Cross a reed bed on a crooked boardwalk toward a heron statue. | Both cross the planks. A missed turn leads to a shallow recovery bank. |
| Alpine pass | Climb a switchback toward a red shelter above the snow line. | Both reach the shelter without invisible ledges. Hooves stay readable against snow. |
| Tidal flats | Ride to a stranded boat along a curved beach. Mark a higher return path. | Both can find the high route with the low path closed by a test barrier. |
| Desert oasis | Follow the silhouette of a split rock to a hidden spring. | From either start, a rider can reach the spring without following a map pin. |
| Orchard hills | Weave through rows of trees toward a windmill and a produce stall. | A galloping pair can pass each other without losing sight of the next turn. |

## Game mechanics

Choose one rule and one way to try to break it. Let the server decide the outcome.

| Slice | Smallest playable version | Check with a friend |
| --- | --- | --- |
| Relay race | Pass a ribbon inside a marked zone on a two-leg course. | Only its holder can pass it. Both see the same finisher and time. |
| Carrot patch | Plant a supplied seed, water it and harvest a carrot. | Competing harvests yield one carrot. Repeated watering cannot skip a growth stage. |
| Barter | Exchange one apple for one carrot at a stall using temporary stock. | Canceling preserves both items. Accepting twice transfers them once. |
| Hoofprint hunt | Leave a short trail of fading prints for another horse. | A friend can track the correct fork. Old prints expire for both players. |
| Picnic | Spend one of two snacks to restore a single missing energy point. | A full horse consumes nothing. Two rapid requests cannot spend the same snack. |
| Ordered checkpoints | Ride through two fixed gates in sequence to complete a lap. | Skipping the first gate scores zero. A valid lap increments the count once. |

## Gathering and characters

Make joining and leaving easy. For the first version, use session state and a small meeting area.

| Slice | Smallest playable version | Check with a friend |
| --- | --- | --- |
| Supper club | Set two places and serve a shared hay dinner when both arrive. | Each seat holds one guest. Leaving frees the seat for someone else. |
| Lost foal | Lead a wandering foal from the well to its paddock. | It follows one leader at a time and waits safely if the leader leaves. |
| Market day | Offer one item from a stall and let a visitor claim it. | The seller and visitor agree on whether the shelf is empty. |
| Barn dance | Start a short synchronized hoof stomp inside a barn. | A late dancer joins on the next beat. Exiting restores normal movement. |
| Ribbon stand | Pick a mane ribbon from three colors. | A friend joining later sees the chosen color. An invalid choice leaves it unchanged. |
| Guest builder | Give another horse temporary permission to move one prop. | They can move it after the grant. Revocation blocks their next attempt. |

## Weather and time

Drive the shared transition from one server clock. A short test cycle lets a contributor see both states in one visit.

| Slice | Smallest playable version | Check with a friend |
| --- | --- | --- |
| Rain puddle | Rain fills a dip beside the trail. Ride through it to make a splash. | Both see a splash when wet. The same crossing stays quiet when dry. |
| Lantern hour | A market stall lights up at dusk and goes dark at dawn. | A late visitor sees the right lighting immediately. The trail remains visible. |
| Fog bank | A low cloud crosses a meadow with a line of guide posts. | Both riders can find the exit in dense fog and see the valley afterward. |
| First snow | Snow covers a courtyard and reveals fresh tracks. | Both see new tracks. The thaw clears them without bringing old tracks back. |
| Windmill | A gust turns the sails and swings a weather vane. | Both agree on wind direction. A calm interval stops the sails. |
| High tide | Raise water across a shortcut and leave a safe bank open. | An arriving horse sees the correct crossing state. A rider already there can escape. |

## Comedy

Give the joke a short lifetime or an obvious exit. Test what happens to a horse that ignores it.

| Slice | Smallest playable version | Check with a friend |
| --- | --- | --- |
| Horse mayor | Hold a one-minute vote on whether the village needs wider doors. | Each horse gets one vote. A tie elects nobody. |
| Speed trap | Post a walking limit on a racetrack and print silly tickets. | A gallop earns one ticket per pass. A walk earns none. Tickets cost nothing. |
| Goat critic | A goat rates the first dish served at a test counter. | Both diners see one verdict. The goat leaves before the next meal. |
| Carrot bank | Issue a receipt for one deposited carrot at a booth. | The bank returns it once. The receipt cannot buy a second carrot. |
| Honest work | Pay a horse one hat for carrying a box to the next barn. | Two horses delivering the same box earn one hat between them. |
| Village laws | An opt-in booth declares that every greeting must rhyme until sunset. | Participants see the decree expire. Passing horses keep their normal controls. |

## When two ideas meet

Combine slices after each works alone. Test the combination with one feature disabled, one late join and one rejected action. For example, the race still needs a way to start if the bell is absent. A visitor joining mid-race sees the current lap. Ringing the bell again cannot restart an active race.
