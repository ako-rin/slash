#ifndef DEBUG_MACRO
#define DEBUG_MACRO

#include "DrawDebugHelpers.h"

#define DRAW_SPHERE(Location) if (GetWorld()) DrawDebugSphere(GetWorld(), Location, 12.f, 12, FColor::Red, false, 30);
#define DRAW_LINE(StartLocation, EndLocation) if (GetWorld()) DrawDebugLine(World, StartLocation, EndLocation, FColor::Green, true, -1.f, 0, 1.0f);
#define DRAW_POINT(Location) if (GetWorld()) DrawDebugPoint(World, Location, 15.f, FColor::Magenta, true, -1, 0);
#define DRAW_VECTOR(StartLocation, EndLocation) if (GetWorld()) \
	{ \
	DrawDebugLine(World, StartLocation, EndLocation, FColor::Green, true, -1.f, 0, 1.0f);\
	DrawDebugPoint(World, EndLocation, 15.f, FColor::Magenta, true, -1, 0); \
	}
#endif