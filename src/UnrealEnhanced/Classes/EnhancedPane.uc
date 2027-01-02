// Before and behind a hole in a wall: for the map the wall still stands there, so a shot that would hit it goes on from the other side
class EnhancedPane extends Actor;
#exec MESH MODELIMPORT STATICMESH MODELFILE="../UnrealEnhanced/Models/Cube.obj" NAME=Cube
#exec MESHMAP SETTEXTURE MESHMAP=Cube NUM=0 TEXTURE=Grit
#exec STATICMESH GROUP NAME=Cube INDEX=0 FLAGS="TwoSided" TEX=0 SMOOTH=0
var Enhanced Mod; var int Hole;
function TakeDamage(int Damage, Pawn By, vector At, vector Momentum, name Kind)
{
	if (By != None && Kind != 'Exploded' && Momentum != vect(0,0,0)) Mod.Onwards(Hole, Damage, By, At, Momentum, Kind);
}
defaultproperties
{
	DrawType=DT_Mesh
	Mesh=Mesh'Cube'
	bHidden=True
	bProjTarget=True
	bUseMeshCollision=True
	RemoteRole=ROLE_None
}
