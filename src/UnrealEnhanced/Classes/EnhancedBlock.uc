// Stands where one of our things stands, and only what the engine's physics moves bounces off it: that wants bBlockActors, which would also stop the creatures
class EnhancedBlock extends Actor;
defaultproperties
{
	DrawType=DT_Mesh
	bHidden=True
	bUseMeshCollision=True
	bCollideActors=True
	bBlockActors=True
	bBlockRigidBodyPhys=True
	bBlockZeroExtentTraces=False
	bBlockNonZeroExtentTraces=False
	RemoteRole=ROLE_None
}
