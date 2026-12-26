# Playing The Pearl, Qatar

The [browser edition](Browser.md) starts at the island explorer. This page covers the original driving mode.

The simulator drops you on Street 201 in Qanat Quartier, facing the canal crossing. The engine draws the view from the car's current position. You can stop, change direction, leave the guided route and drive back through the same streets. Quick links: [Resume development on a fresh Mac](continuation/README.md), [realism plan](continuation/The-Pearl-realism-plan.pdf), [progress towards 95% road coverage](continuation/Coverage.md).

## First minute

Unzip the download and open **The-Pearl-Bahriya.app** on the Mac. It includes the map, sun and sky lighting, vehicle and environmental sound, scenery and controls. There is no account, network connection or third-party engine to start. The first launch shows the main keys in a sheet. Help → How to Drive shows them again.

macOS blocks the first launch because the app is signed only for local use and is not notarised by Apple. To allow it:

1. Open the app once and close the warning without moving the app to the Bin.
2. Open System Settings, then Privacy & Security.
3. Choose **Open Anyway** beside the message about the app, then confirm.

The current download needs macOS 27.2 or later and a Mac with Apple silicon. A build from source accepts macOS 27.0 or later; it has not been tested on 27.0 or 27.1.

The car waits with the parking brake on. Accelerate to move away, or press **T** for a continuous drive that stops at the canal. Any steering, throttle or braking input puts you in control. To try the other approach, press **0** for Al Safliya Street and head for the twin towers.

| Action | Control |
| --- | --- |
| Accelerate, steer, brake | W, A or D, S or use the arrow keys |
| Reverse | Hold S or ↓ at a stop. From speed it brakes, pauses a second, then backs up. Let go once stopped and the car waits. R + W also works |
| Handbrake | Space |
| Look around or centre the view | Drag or right-click |
| Look behind | Hold X |
| Cockpit, chase or bonnet view | C |
| Morning, dawn or late afternoon | L |
| Night or return to the previous daylight | N |
| Switch marine haze on or off | H |
| Toggle clear blue sky in bright daylight | B |
| Canal tour or Isola Dana drive | T or I |
| St Regis arrival on Marsa Arabia | J |
| Corso Venezia over the canal | V |
| Porto gateway along Pearl Boulevard | G |
| Street 181 towards Viva Bahriya | E |
| Pearl Boulevard towards Floresta Gardens | F |
| Al Safliya Street through the entrance arch | K |
| Toggle hands-free driving | P. Off stops the car in its lane |
| Put the car back on the nearest lane | Delete |
| Return to the last numbered start or the launch start | Shift-Delete |
| Sound | M |
| Go back to where a drive took you away | Drive → Return to Where I Was |
| Save a picture in the Pictures folder | ⌘ S |
| Full screen | ⌃ ⌘ F |
| Open the driving map and controls | ⌘ / or Help → Driving Map and Controls |
| Quit | ⌘ Q |

The [driving map](../assets/guide/Map.pdf) shows the ten starts. Select **1** for Qanat Quartier, **2** for Abraj Quartier, **3** for Porto Arabia, **4** for Medina Centrale, **5** for Viva Bahriya, **6** for Corso Venezia, **7** for Marsa Malaz, **8** for Fasht Al Heraif, **9** for Pearl Boulevard and **0** for the outside approach. While you drive, the numbers and the drives below need **Shift**, so a stray key cannot end your trip. At rest they work alone. The [controls](controls.md) include a gamepad layout and notes for other keyboards.

Every drive, view and light is also in the menus. The title bar names the street and the district you are in. The game remembers the window, view, light and sound for the next launch. For less load on a laptop, choose View → Frame Rate → 30 or a lower resolution in the same menu. The standard limit is 2560 × 1440 pixels, and Full Resolution uses every pixel of the display.

## Drives around the island

Press **I** for the [guided 2.06 km drive](Causeway.md). It crosses the bridge, follows Ras Saihan and stops just before the tip. Press **I** again to start over.

Press **E** to drive east from Street 181 towards Viva Bahriya. **F** starts just past the water garden and follows the park to the Floresta fountain. **V** takes you over the canal on Corso Venezia and **G** starts at the Porto gateway. The car sets off in traffic. Steer or brake to take over. **K** starts before the blue kiosks on Al Safliya Street, facing the Abraj towers. **B** gives all five [drives](DriveStarts.md) a clear blue sky in daylight.

Press **J** for the [598 m hotel approach](ArrivalDrive.md). The car passes through the arch at Street 110, crosses the bridge and climbs to the St Regis entrance. Allow about two minutes. Press **N** during any drive for [night lighting](Night.md). Press it again to restore daylight, or choose a different sun position with **L**.

To drive there yourself, choose **8** for Fasht Al Heraif. Head east over the Ras Saihan bridge. The causeway continues for about 1.93 kilometres beyond the far abutment. Follow the main road by hand past the private islets to the turning circle. See the [extended chart](../assets/guide/Map.pdf).

![Driving in Qanat Quartier](views/Cruiser.jpg)

![The island from above the water](views/Over-water.jpg)

## What is reconstructed

The map supplies the road and building layout. The engine constructs bridge decks, canal crossings and the underpass in 3D. The 159.85 km total counts mapped centrelines, including mainland approaches, individual carriageways, private lanes and service roads. The 3D streets, architecture, vehicles, furniture, people and boats are built in C++ from the map and hand-authored models. The graphics code uses Metal. The supplied reference film, real drives and aerial photos informed modelling and comparison. YouTube footage is external reference material and is unnecessary to play.

Street 201 and the main entrance have the closest survey coverage. The farther parts of the island use more repeated building, planting and street kits. Rooflines, unseen elevations, traffic paths, pool depths and details hidden from the road include estimates. The handling and automatic traffic are simulations of ordinary driving. The local car model and ambient audio are original interpretations.

See the [credits](../assets/guide/Credits.txt), also under Help → Credits, [map notes](map.md), [materials](materials.json), [vehicle description](Vehicles.md) and [lighting overview](Illumination.md).
