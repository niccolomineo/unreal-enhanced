// One of our things on the move: carried, thrown or falling. Its models follow it. Once it lies still they stand there by themselves, and this goes
class EnhancedProp extends PhysicsProp;
var Enhanced Mod;
var int Thing;          // of Enhanced.T
var int Part[4], Parts; // of Enhanced.A
var transient EnhancedJet Leak; var vector Hole; var float Left;
var float Still, Dusty; var vector Known, There; var int Near[12]; // the models around Known are solid for it

function Set(Enhanced M, int I)
{
	local int K; local PXC_BoxCollision Box; local vector E, D; local float F;
	Mod = M; Thing = I; E = M.T[I].E;
	for (K = 0; K < M.Models && Parts < ArrayCount(Part); K++)
		if (M.A[K].T == I + 1) { Part[Parts++] = K; M.Away[K] = 2; M.Piece[K].Free(); }
	SetCollisionSize(FMax(E.X, E.Y), E.Z);
	Box = PXC_BoxCollision(PX_RigidBodyData(PhysicsData).CollisionShape);
	F = 1; // things stand closer than the boxes around them: these must not push each other away
	for (K = 0; K < M.Things; K++)
	{
		D = M.Now[K] - Location;
		if (K != I && M.T[K].bLight && M.Broken[K] == 0 && Abs(D.Z) < E.Z + M.T[K].E.Z - 0.5) F = FMin(F, FMax(Abs(D.X) / (E.X + M.T[K].E.X), Abs(D.Y) / (E.Y + M.T[K].E.Y)));
	}
	F = FMax(F, 0.5); E.X *= F; E.Y *= F;
	Box.Extent = E * 2; // from side to side
	Mass = FClamp(E.X * E.Y * E.Z * 0.004, 4, 90);
	if (M.T[I].Of == 1 || M.T[I].Of == 4) Buoyancy = Mass * 0.3; else Buoyancy = Mass * 1.3;
	CrushDamageScaling = Mass / 90;
	bCollideWorld = true; SetCollision(true, true, true, true);
	SetPhysics(PHYS_RigidBody);
}
function Tick(float Delta)
{
	local int K; local EnhancedMesh M; local vector At;
	if (Mod == None) return;
	if (Leak != None) Blow(Delta);
	if (VSize(Location - Known) > 60) { Known = Location; Mod.Firm(Location, 120); }
	At = Location; if (CurrentCarrier == None) At.Z += Mod.Settle(Location, Rotation, Mod.T[Thing].E, There, Near);
	Mod.Now[Thing] = At; Mod.Turn[Thing] = Rotation;
	if (Mod.Bare[Thing] == 0 && VSize(At - Mod.T[Thing].P) > 8) Mod.Uncover(Thing);
	Shine(FMin(Delta * 5, 1));
	for (K = 0; K < Parts; K++)
	{
		M = Mod.Piece[Part[K]];
		M.SetLocation(At + ((Mod.A[Part[K]].P - Mod.T[Thing].P) >> Rotation)); M.SetRotation(Rotation);
		Mod.Box[Part[K]] = M.GetBoundingBox(true);
	}
	if (CurrentCarrier != None || VSize(Velocity) > 4 && !PhysicsData.IsSleeping()) { Still = 0; return; }
	Still += Delta;
	if (Still > 0.6) Rest();
}
// A canister with a hole in it flies about until it is empty
function Burst(vector At)
{
	Hole = (At - Location) << Rotation; if (VSize(Hole) < 2) Hole = vect(3,0,0);
	Leak = Spawn(class'EnhancedJet',,, At, rot(0,0,0)); Leak.Aim(Normal(Hole >> Rotation)); Left = 2.5 + FRand();
}
function Blow(float Delta)
{
	local vector Out;
	Left -= Delta; Still = 0; Out = Hole >> Rotation;
	if (Left <= 0) { Leak.Empty(); Leak = Nothing_(); return; }
	Leak.SetLocation(Location + Out); Leak.Aim(Normal(Out));
	PhysicsData.Impulse(Normal(Out) * (-700 * Mass * Delta * FMin(Left, 1)), Location + Out);
}
function EnhancedJet Nothing_() { local EnhancedJet J; return J; } // ponytail: this compiler dies on a plain None
// As light as where it is now, against where its light was worked out
function Shine(float Share)
{
	local int K; local vector Here, Home, F; local EnhancedMesh M;
	if (!Mod.Light(Location, Here) || !Mod.Light(Mod.T[Thing].P, Home)) return; // ponytail: far from where anything can be picked up nobody knows, and it stays as it was
	Here = (Here - Home) * 1.7 / 12;
	for (K = 0; K < Parts; K++)
	{
		M = Mod.Piece[Part[K]]; F = Mod.A[Part[K]].G; if (F.X <= 0) continue;
		F.X = FMin(F.X * 2 ** Here.X, 1); F.Y = FMin(F.Y * 2 ** Here.Y, 1); F.Z = FMin(F.Z * 2 ** Here.Z, 1);
		M.Shine(M.Tone + (F - M.Tone) * Share);
	}
}
function Rest()
{
	local int K; local Pawn P;
	foreach RadiusActors(class'Pawn', P, CollisionRadius + 60) if (Abs(P.Location.X - Location.X) < P.CollisionRadius + CollisionRadius + 2 && Abs(P.Location.Y - Location.Y) < P.CollisionRadius + CollisionRadius + 2 && Abs(P.Location.Z - Location.Z) < P.CollisionHeight + CollisionRadius) return; // nobody is to get stuck in it
	Shine(1);
	for (K = 0; K < Parts; K++) Mod.Piece[Part[K]].Harden();
	Destroy();
}
function bool IsStillCarrying(Pawn Other) // a little lower than the eyes, so that one sees where one goes
{
	local vector V;
	V = GetCarryOffset(Other) - vect(0,0,1) * (4 + CollisionHeight * 0.8);
	if (ActiveConstraint != None) ActiveConstraint.SetLocation(V + Other.Velocity * (Level.LastDeltaTime * 10), Other.Rotation);
	return VSize(Location - V) < 100 + CollisionRadius;
}
function TakeDamage(int Damage, Pawn By, vector At, vector Momentum, name Kind)
{
	Mod.Harm(Thing, Damage, At, Momentum, Kind, By);
}
function PhysicsImpact(float Threshold, vector At, vector N, Actor Other)
{
	if (CurrentCarrier != None) return;
	if (Threshold > 120) Mod.Knock(At, Threshold, Instigator);
	if (Mod.T[Thing].Of == 7 && Threshold > 260) { Mod.Harm(Thing, 100, At, Velocity, 'Crushed', Instigator); return; }
	if (Mod.T[Thing].Of > 3) { if (Threshold > 50 && Level.TimeSeconds > Dusty) { Dusty = Level.TimeSeconds + 0.12; if (Mass > 8) PlaySound(Sound'GrenadeFloor', SLOT_None, FClamp(Threshold / 500, 0.1, 0.8),, 1100, 0.5 + 0.2 * FRand()); else PlaySound(Sound'Shell2', SLOT_None, FClamp(Threshold / 300, 0.15, 1),, 900, 0.6 + 0.3 * FRand()); } return; } // it clanks
	if (Threshold > 60) PlaySound(Sound'Endpush', SLOT_None, FClamp(Threshold / 400, 0.2, 1),, 900, 1.2 + 0.6 * int(Mod.T[Thing].Of == 1) + FRand() * 0.3);
	if (Threshold > 200 && Level.TimeSeconds > Dusty) { Dusty = Level.TimeSeconds + 0.3; Mod.Dust(At, 3 + VSize(Mod.T[Thing].E) * 0.3, 3, FMin(Threshold / 800, 0.7)); }
	if (Mod.T[Thing].Of == 1 && Threshold > 350) Mod.Harm(Thing, Threshold * 0.05, At, Velocity, 'Crushed', Instigator); // clay
}
defaultproperties
{
	Begin Object Class=PX_RigidBodyData Name=PropBody
		Begin Object Class=PXC_BoxCollision Name=PropBox
		End Object
		CollisionShape=PropBox
	End Object
	PhysicsData=PropBody
	Physics=PHYS_None
	DrawType=DT_None
	bUseMeshCollision=False
	bCollideActors=False
	bCollideWorld=False
	bBlockActors=False
	bBlockPlayers=False
	bProjTarget=True
	RemoteRole=ROLE_None
}
