// What moving lights add to one of the models: that model once more, lit by those lights alone and added to what is there
class EnhancedGlow extends Actor transient;
var int Of; // which model, counted from 1
defaultproperties
{
	DrawType=DT_Mesh
	bUnlit=False
	bSpecialLit=True
	AmbientGlow=0
	ScaleGlow=2
	RemoteRole=ROLE_None
}
