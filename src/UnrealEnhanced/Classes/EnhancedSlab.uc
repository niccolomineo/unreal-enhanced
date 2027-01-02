// A floor, a step or a rail of ours: one can stand on it
class EnhancedSlab extends Actor;
function Fit(vector Half)
{
	DrawScale3D = Half * 0.02; // the cube is 100 wide
	SetCollision(true, false, true); // creatures pass: their paths know nothing of it
}
defaultproperties
{
	DrawType=DT_Mesh
	Mesh=Mesh'Cube'
	bHidden=True
	bUseMeshCollision=True
	bWorldGeometry=True
	bProjTarget=True
	bBlockRigidBodyPhys=True
	RemoteRole=ROLE_None
}
