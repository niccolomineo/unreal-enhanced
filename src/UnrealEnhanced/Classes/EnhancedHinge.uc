// What opens when somebody comes near: doors for everybody, the lids of chests for the player, who finds something the first time
class EnhancedHinge extends Actor;
var Enhanced Mod; var int Which;     // of Enhanced.Hinge
var int Part[4], Parts;              // of Enhanced.A
var float Open, Goal, Wait; var vector Mid;
var bool bLid, bFound; var int Chest; // which of the chests it is
var class<Inventory> Find[6];
var Sound Creak, Shut;

function Set(Enhanced M, int I)
{
	local int K;
	Mod = M; Which = I; bLid = Abs(M.Hinge[I].X.Z) < 0.5;
	for (K = 0; K < ArrayCount(M.A) && Parts < ArrayCount(Part); K++) if (M.A[K].T == M.Hinge[I].T) { Part[Parts++] = K; Mid = (M.Box[K].Min + M.Box[K].Max) * 0.5; }
	Creak = Sound(DynamicLoadObject("DoorsAnc.wdstrt23", class'Sound', true)); Shut = Sound(DynamicLoadObject("DoorsAnc.wdend02", class'Sound', true));
	SetLocation(Mid);
}
function vector Spin(vector V) // around the hinge, by as much as it is open
{
	local vector X; local float F;
	X = Mod.Hinge[Which].X; F = Mod.Hinge[Which].Far * Open * Open * (3 - 2 * Open);
	return V * Cos(F) + (X Cross V) * Sin(F) + X * ((X Dot V) * (1 - Cos(F)));
}
function Carry(out vector P, out rotator R) // where something that belongs to it is now
{
	local vector X, Y, Z;
	GetAxes(R, X, Y, Z); R = OrthoRotation(Spin(X), Spin(Y), Spin(Z)); P = Mod.Hinge[Which].P + Spin(P - Mod.Hinge[Which].P);
}
function bool Wanted()
{
	local Pawn P; local vector D;
	if (bLid)
	{
		D = Mid - Mod.Me.Location; D.Z -= Mod.Me.EyeHeight;
		return VSize(D) < 190 && Open > 0 || VSize(D) < 95 && Normal(D) Dot vector(Mod.Me.ViewRotation) > 0.6;
	}
	foreach RadiusActors(class'Pawn', P, 100 + 40 * int(Open > 0), Mid) if (P.Health > 0 && P.Mesh != None) return true;
	return false;
}
function Tick(float Delta)
{
	local int K; local vector P; local rotator R; local EnhancedMesh M; local Inventory I;
	if (Mod == None || Mod.Me == None) return;
	if (Mod.Broken[Mod.Hinge[Which].T - 1] == 1) { Destroy(); return; }
	Wait -= Delta;
	if (Wait <= 0)
	{
		Wait = 0.15;
		if (Wanted()) { if (Goal == 0) PlaySound(Creak, SLOT_None, 0.6,, 700, 1.1 + 0.5 * int(bLid)); Goal = 1; }
		else { if (Goal == 1) PlaySound(Shut, SLOT_None, 0.5,, 700, 1.1 + 0.5 * int(bLid)); Goal = 0; }
	}
	if (Open == Goal) return;
	if (Goal > Open) Open = FMin(Open + Delta * 2.2, 1); else Open = FMax(Open - Delta * 1.2, 0);
	for (K = 0; K < Parts; K++)
	{
		M = Mod.Piece[Part[K]]; P = Mod.A[Part[K]].P; R = rot(0,0,0); Carry(P, R);
		M.SetLocation(P); M.SetRotation(R); if (M.Twin != None) M.Twin.Destroy(); M.bBlockNonZeroExtentTraces = Open == 0; M.SetCollision(true, false, Open == 0); // open, it holds nobody up, and nobody steps onto it: only shots meet it
		Mod.Box[Part[K]] = M.GetBoundingBox(true);
	}
	if (Open == 1 && bLid && !bFound)
	{
		bFound = true;
		P = Mod.T[Mod.Hinge[Which].On - 1].P + vect(0,0,4);
		for (K = 0; K < 60 && I == None; K += 6) I = Spawn(Find[Chest % ArrayCount(Find)],,, P + vect(0,0,1) * K, rotator(Mod.Hinge[Which].X)); // it needs more room than the chest has
		if (I != None) { I.RespawnTime = 0; I.bCollideWorld = false; I.SetLocation(P); }
		Log("ENHANCED opened chest " $ Chest $ ": " $ I);
	}
}
defaultproperties
{
	DrawType=DT_None
	Find(0)=Class'UnrealShare.Bandages'
	Find(1)=Class'UnrealShare.Flare'
	Find(2)=Class'UnrealI.Seeds'
	Find(3)=Class'UnrealShare.Bandages'
	Find(4)=Class'UnrealI.Seeds'
	Find(5)=Class'UnrealShare.Flare'
	RemoteRole=ROLE_None
}
