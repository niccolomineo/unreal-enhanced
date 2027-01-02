// On either side of a hole in a wall: tells creatures that one can pass there. The game's own paths know nothing of it
class EnhancedGate extends NavigationPoint;
function Join(NavigationPoint To)
{
	local int D;
	D = VSize(To.Location - Location);
	AddReachSpec(GenReachSpec(self, To, D, 42, 50, 1), To); // 1: for all who walk
	To.AddReachSpec(GenReachSpec(To, self, D, 42, 50, 1), self);
}
function int Settle() // among the level's points that one reaches from here
{
	local NavigationPoint N; local int I;
	for (N = Level.NavigationPointList; N != None; N = N.NextNavigationPoint) if (N == self) break;
	if (N == None) { NextNavigationPoint = Level.NavigationPointList; Level.NavigationPointList = self; }
	foreach RadiusActors(class'NavigationPoint', N, 900)
		if (I < 6 && EnhancedGate(N) == None && FastTrace(N.Location) && CanReachPoint(Location, N.Location, 18, 39, 300, 300)) { Join(N); I++; } // ponytail: that a large one fits too is taken for granted
	return I;
}
defaultproperties
{
	bStatic=False
	bCollideWhenPlacing=False
	bNoStrafeTo=True
	CollisionRadius=20
	CollisionHeight=40
}
