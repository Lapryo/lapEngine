#pragma once

/*

WISHLIST:
- Snapshots
- Make projects even more compact
- Consider ways to make projects less prone to reverse engineering
- Add more utilities and features to the engine
- Remove dependencies on external libraries so there's even less bloat (only get
what is needed!)
- Make the actual editor for the engine (currently just a viewer/debugger)
- Rewrite the engine in a more modern way with no AI
- Multithreading support
- Persistent attribute for assets
- Add Yoga for UI
- Allow full control of what gets included with lapEngine

TODO:

*/

#include "app.hpp"
#include "elements.hpp"
#include "etypes.hpp"
#include "eutil.hpp"
#include "event.hpp"
#include "system.hpp"

#include "systems.hpp"

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include "json/structs.hpp"
#include "json/unpacker.hpp"

#include "project/deserializer.hpp"
