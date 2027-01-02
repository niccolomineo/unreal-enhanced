// Footsteps that sound like what one walks on. The game can do it, but the surfaces of this level don't say what they are made of
class EnhancedSteps extends FootStepManager;
static final function int Of(Texture T) // 1 rock, 2 earth, 3 metal, 4 wood, 5 grass, 11 cloth; in the order of Texture.SurfaceType
{
	local string S;
	if (T == None) return 1;
	S = Caps(string(T));
	if (InStr(S, "GRASS") >= 0) return 5;
	if (InStr(S, "DIRT") >= 0 || InStr(S, "ABASIC") >= 0) return 2;
	if (InStr(S, "WOOD") >= 0 || InStr(S, "MSTEPS") >= 0) return 4;
	if (InStr(S, "CLTH") >= 0) return 11;
	if (InStr(S, "BRK") >= 0 || InStr(S, "NALICAST") == 0 || InStr(S, "GENEARTH") == 0) return 1;
	if (InStr(S, "MINE") == 0 || InStr(S, "PLAYRSHP") == 0 || InStr(S, "RUST") >= 0) return 3;
	return 1;
}
simulated static function bool OverrideFootstep(Pawn Other, out Sound Step, out byte WetSteps)
{
	local Texture T; local int K;
	if (Super.OverrideFootstep(Other, Step, WetSteps)) return true;
	if (Other == None || Other.bDeleteMe) return false;
	if (EnhancedSlab(Other.Base) != None) K = 4;
	else
	{
		T = Other.GroundTexture;
		if (T == None) Other.TraceSurfHitInfo(Other.Location, Other.Location - vect(0,0,1) * (Other.CollisionHeight + 30),,, T);
		if (T == None && Mover(Other.Base) != None) K = 3; else K = Of(T); // lifts and hatches
	}
	if (K == 5 && FRand() < 0.5) Step = Sound(DynamicLoadObject("Footsteps.Grass_leaves1_0" $ (1 + Rand(4)), class'Sound')); // there are only two of grass alone
	else Step = Sound(DynamicLoadObject(class'FootStepManager'.Default.FootStepSounds[(K - 1) * 4 + Rand(4)], class'Sound'));
	return Step != None;
}
defaultproperties
{
}
