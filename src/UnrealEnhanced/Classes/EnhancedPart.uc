// What a broken thing comes apart into: a board, a stave, a shard
class EnhancedPart extends Actor;
var bool bWood;
var int Age; var Enhanced Mod; var vector Size, There; var int Near[12];
function Fly(vector Half, vector Speed, vector Spin)
{
	local PX_RigidBodyData Body; local PXC_BoxCollision Box;
	Size = Half; Body = PX_RigidBodyData(PhysicsData); Box = PXC_BoxCollision(Body.CollisionShape);
	Box.Extent.X = FMax(Half.X * 2, 1); Box.Extent.Y = FMax(Half.Y * 2, 1); Box.Extent.Z = FMax(Half.Z * 2, 1); // from side to side
	Mass = FClamp(Half.X * Half.Y * Half.Z * 0.02, 2, 200);
	if (bWood) Buoyancy = Mass * 1.4; else Buoyancy = Mass * 0.3;
	Velocity = Speed; Body.AngularVelocity = Spin;
	bCollideWorld = true;
	SetPhysics(PHYS_RigidBody);
	SetTimer(4 + FRand(), true);
}
function Tick(float Delta) { if (Physics == PHYS_RigidBody && Mod != None) PrePivot.Z = Mod.Settle(Location, Rotation, Size, There, Near); }
function Timer() // once it lies still it is only a picture; later, when nobody looks, it goes
{
	Age++;
	if (Physics == PHYS_RigidBody && (PhysicsData.IsSleeping() || Age > 5)) SetPhysics(PHYS_None);
	if (Age > 20 && Level.TimeSeconds - LastRenderedTime > 5) Destroy();
}
function TakeDamage(int Damage, Pawn By, vector At, vector Momentum, name Kind)
{
	if (Physics == PHYS_RigidBody) PhysicsData.Impulse(Momentum * 0.3, At);
}
function PhysicsImpact(float Threshold, vector At, vector Normal, Actor Other)
{
	if (Threshold < 120 || Age > 0 || FRand() > 0.3) return;
	if (bWood) PlaySound(Sound'Endpush', SLOT_None, FClamp(Threshold / 400, 0.2, 1),, 900, 1.2 + FRand() * 0.5); else PlaySound(Sound'Endpush', SLOT_None, FClamp(Threshold / 400, 0.2, 1),, 900, 1.8 + FRand() * 0.5);
}
defaultproperties
{
	Begin Object Class=PX_RigidBodyData Name=PartBody
		Begin Object Class=PXC_BoxCollision Name=PartBox
		End Object
		CollisionShape=PartBox
	End Object
	PhysicsData=PartBody
	DrawType=DT_Mesh
	bUnlit=true
	ScaleGlow=2
	RemoteRole=ROLE_None
	CollisionRadius=4
	CollisionHeight=4
	VisibilityRadius=4000
}
