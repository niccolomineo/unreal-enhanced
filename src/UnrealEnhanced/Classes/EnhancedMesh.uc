// One of the models that stand in for the old surfaces. Its light comes with it: Sprite is laid over it
class EnhancedMesh extends Actor;
#exec TEXTURE IMPORT NAME=Grit FILE="../UnrealEnhanced/Textures/Grit.png" MIPS=ON LODSET=LODSET_None
#exec TEXTURE IMPORT NAME=Cover FILE="../UnrealEnhanced/Textures/Cover.png" MIPS=OFF
#exec TEXTURE IMPORT NAME=Crag FILE="../UnrealEnhanced/Textures/Crag.png" MIPS=ON LODSET=LODSET_None
var Enhanced Mod;
var int Which; // of Enhanced.A
var int Thing; // that it is part of, counted from 1
function Harden() // one can walk into it, and shoot it. Monsters can pass: their paths know nothing of it
{
	SetCollision(false, false, false);
	bUseMeshCollision = true; bWorldGeometry = true; bProjTarget = true;
	SetCollision(true, false, true);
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
