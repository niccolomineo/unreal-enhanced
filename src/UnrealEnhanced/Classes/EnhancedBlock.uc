// Flying pieces bounce off it: stands where a thing stands, for as long as they fly
class EnhancedBlock extends Actor;
defaultproperties
{
	DrawType=DT_Mesh
	bHidden=True
	bUseMeshCollision=True
	bCollideActors=True
	bBlockActors=True
	bBlockRigidBodyPhys=True
	LifeSpan=6
	RemoteRole=ROLE_None
}
