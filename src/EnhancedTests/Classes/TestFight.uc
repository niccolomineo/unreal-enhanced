// Plays: ?Paths=1 looks whether our trees block the level's paths; ?Doors=1 moves doors and lifts; ?Fight=1 fires real rockets and flares and lets characters walk about, to see that nothing breaks or slows down. Follows the views of TestViews
class TestFight extends Mutator;
var TestViews V; var int Last, Ticks; var float Worst, Sum; var int Frames; var EnhancedMesh Em;
function int Get(string K) { return int(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), K)); }
function Tick(float Delta)
{
	local vector P; local rotator R; local Projectile S; local int I; local Pawn N; local Mover W; local NavigationPoint F; local Actor A, B, X; local int D, K, Specs, Hits; local vector At, Way, U, W2;
	if (V == None) { foreach AllActors(class'TestViews', V) break; return; }
	if (V.Count == 0) return;
	Ticks++;
	if (V.Count != Last)
	{
		if (V.Count == 1 && Get("Paths") == 1) // do our trees stand in the way of those who follow the level's own paths?
		{
			foreach AllActors(class'NavigationPoint', F) Log("TRIAL nav " $ int(F.Location.X) $ "," $ int(F.Location.Y) $ "," $ int(F.Location.Z + 20));
			foreach AllActors(class'NavigationPoint', F)
				for (I = 0; I < 16; I++)
				{
					if (F.Paths[I] < 0) continue;
					F.describeSpec(F.Paths[I], A, B, D, K);
					if (A == None || B == None) continue;
					Specs++; U = A.Location; W2 = B.Location;
					foreach TraceActors(class'Actor', X, At, Way, W2, U, vect(17,17,20)) if (X.IsA('EnhancedPost') || X.IsA('EnhancedSlab') || X.IsA('EnhancedMesh') && X.bBlockActors) { Hits++; Log("TRIAL path " $ A.Name $ " - " $ B.Name $ " blocked by " $ X $ " at " $ X.Location); break; }
				}
			Log("TRIAL paths " $ Specs $ " blocked " $ Hits);
		}
		if (Frames > 0) Log("TRIAL fight " $ Last $ ": slowest frame " $ Worst * 1000 $ " ms, mean " $ Sum / Frames * 1000);
		Last = V.Count; Ticks = 0; Worst = 0; Sum = 0; Frames = 0;
		if (Last == 3 && Get("Doors") == 1) foreach AllActors(class'Mover', W) { Log("TRIAL door " $ W $ " at " $ W.Location $ " state " $ W.GetStateName()); W.InterpolateTo(1, 0.3); } // as they stand in view 2, moved from view 3 on
		if (Last == 2) for (I = 0; I < Get("Crowd"); I++) { N = Spawn(class'Nali',,, vect(5700,-7600,-1150) + vect(0,110,0) * (I % 3) + vect(130,0,0) * (I / 3), rot(0,16384,0)); Log("TRIAL crowd " $ N); }
	}
	if (Ticks == 60 && Get("Ask") > 0)
		foreach AllActors(class'EnhancedMesh', Em) if (Em.Mesh != None && Em.Mesh.Name != '' && Em.Which < Em.Mod.Models && Em.Mod.A[Em.Which].N == ("Rock" $ Get("Ask")))
			Log("TRIAL ask " $ Em $ " " $ Em.Mesh $ " hidden " $ Em.bHidden $ " at " $ Em.Location $ " zone " $ Em.Region.ZoneNumber $ " drawn " $ Level.TimeSeconds - Em.LastRenderedTime $ " ago, box " $ Em.GetBoundingBox(true).Min $ " " $ Em.GetBoundingBox(true).Max $ " skin " $ Em.Sprite $ " style " $ Em.Style);
	if (Ticks > 20 && Delta < 1) { Worst = FMax(Worst, Delta); Sum += Delta; Frames++; }
	if (Last > 1 && Ticks % 40 == 30 && Get("Fight") == 1)
	{
		P = V.P.Location + V.P.EyeHeight * vect(0,0,1); R = V.Aim; R.Yaw += (Ticks / 40 - 1) * 1500;
		S = Spawn(class'Rocket', V.P,, P + vector(R) * 60, R); Log("TRIAL fight rocket " $ S);
	}
}
