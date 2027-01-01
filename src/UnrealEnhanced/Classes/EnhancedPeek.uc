// Shows what lies behind a hole in a wall. The engine leaves that out, since in the map the wall still stands: so it is drawn first, as seen from just behind the wall, and the rest over it
class EnhancedPeek extends HudOverlay transient;
var Enhanced Mod;
simulated event PreRender(Canvas C)
{
	local int I; local vector E, D, M, Way; local float Y, Far; local PlayerPawn P; local Actor Nobody;
	if (Mod == None || Mod.Me == None) return;
	P = Mod.Me;
	if (P.ViewTarget != None) return;
	E = P.Location + vect(0,0,1) * P.EyeHeight;
	for (I = 0; I < ArrayCount(Mod.H); I++)
	{
		if (Mod.Broken[Mod.H[I].T - 1] == 0) continue;
		M = Mod.H[I].P + Mod.H[I].Out * Mod.H[I].Deep * 0.5 + vect(0,0,0.5) * Mod.H[I].Tall;
		Way = M - E; Far = VSize(Way);
		D = Mod.H[I].Out; Y = Way Dot D;
		if (Y < 0) { D = -D; Y = -Y; if (Far > 500) continue; } // from outside most of it is there anyway
		if (Far > 1200 || Y < 0.3 * Far || (Way / Far) Dot vector(P.ViewRotation) < 0.45) continue;
		C.DrawPortal(0, 0, C.ClipX, C.ClipY, P, E + Way * ((Y + Mod.H[I].Deep * 0.5 + 14) / Y), P.ViewRotation, P.FOVAngle, true);
		C.DrawActor(Nobody, false, true); // what is drawn now must not hide behind it
		return;
	}
}
defaultproperties
{
	bPreRender=True
	bPostRender=False
}
