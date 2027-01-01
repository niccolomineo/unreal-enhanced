// What moving lights add to one of the mod's models: the same model once more, lit by those lights alone and added to what is there
class GlowMesh extends Actor;
defaultproperties
{
	DrawType=DT_Mesh
	Style=STY_Translucent
	bUnlit=False
	bSpecialLit=True
	AmbientGlow=0
	ScaleGlow=2
	RemoteRole=ROLE_None
}
