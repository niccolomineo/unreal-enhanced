// One of the models that stand in for the old surfaces. Its light comes with it: Sprite is laid over it
class EnhancedMesh extends Actor;
#exec TEXTURE IMPORT NAME=Grit FILE="../UnrealEnhanced/Textures/Grit.png" MIPS=ON LODSET=LODSET_None
#exec TEXTURE IMPORT NAME=Cover FILE="../UnrealEnhanced/Textures/Cover.png" MIPS=OFF
#exec TEXTURE IMPORT NAME=Crag FILE="../UnrealEnhanced/Textures/Crag.png" MIPS=ON LODSET=LODSET_None
var Enhanced Mod;
var int Which; // of Enhanced.A
var int Thing; // that it is part of, counted from 1
var EnhancedBlock Twin;
function Harden() // one can walk into it, and shoot it. Monsters can pass: their paths know nothing of it
{
	SetCollision(false, false, false);
	bUseMeshCollision = true; bWorldGeometry = true; bProjTarget = true;
	SetCollision(true, false, true);
}
function Firm() // solid for what the engine's physics moves, and for nobody else
{
	local Mesh Shape;
	if (Thing > 0)
	{
		if (Twin != None) return;
		Shape = Mesh; Twin = Spawn(class'EnhancedBlock',,, Location, Rotation); Twin.Mesh = Shape; Twin.SetCollision(false, false, false, false); Twin.SetCollision(true, true, false, true);
		return;
	}
	if (bCollideActors) return;
	bUseMeshCollision = true; bBlockZeroExtentTraces = false; bBlockNonZeroExtentTraces = false;
	SetCollision(true, true, false, true);
}
function Free() // nothing meets it any more
{
	SetCollision(false, false, false, false);
	if (Twin != None) Twin.Destroy();
}
function TakeDamage(int Damage, Pawn By, vector At, vector Momentum, name Kind)
{
	if (Thing > 0) Mod.Harm(Thing - 1, Damage, At, Momentum, Kind, By);
}
defaultproperties
{
	DrawType=DT_Mesh
	bUnlit=true
	ScaleGlow=2
	RemoteRole=ROLE_None
}
