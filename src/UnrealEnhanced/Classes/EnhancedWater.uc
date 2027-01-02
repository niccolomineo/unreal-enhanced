// The lakes and falls: they stand in for the painted ones, whose textures Enhanced hides
class EnhancedWater extends EnhancedLakes;
var transient EnhancedWave Wave[1200]; var transient bool bOn;
var int Slide[1000], Slides; var transient byte Under;
var transient TexPanner Veil[3], Bank;
var transient EnhancedWave Streak[2], Shaft[10]; var float Life[10]; var transient EnhancedMotes Motes; var transient EnhancedWave Murk; var transient Texture Shown[8];
var transient EnhancedWave Froth[64]; var float Age[64]; var vector At[64], Go[64];

function Fill()
{
	local EnhancedWave X; local EnhancedSpray S; local int I; local Texture T; local ZoneInfo Z; local Enhanced M;
	bOn = true;
	foreach AllActors(class'EnhancedWave', X) X.Destroy(); // left over in a saved game
	foreach AllActors(class'EnhancedSpray', S) S.Destroy();
	T = Texture(DynamicLoadObject("EnhancedLake.Fall", class'Texture'));
	for (I = 0; I < 3; I++) { Veil[I] = new class'TexPanner'; Veil[I].Material = T; Veil[I].PanningSpeed.Y = -(0.60 + 0.07 * I); Veil[I].InitPanning.Y = 0.37 * I; }
	Bank = new class'TexPanner'; Bank.Material = Texture(DynamicLoadObject("EnhancedLake.Foam", class'Texture')); Bank.PanningSpeed.X = 0.02;
	Slides = 0;
	for (I = 0; I < ArrayCount(W); I++)
	{
		X = Spawn(class'EnhancedWave',,, W[I].P, rot(0,0,0));
		X.Mesh = Mesh(DynamicLoadObject("EnhancedLake." $ W[I].M, class'Mesh'));
		if (X.Mesh == None) Log("ENHANCED missing " $ W[I].M);
		if (W[I].K == 0 || W[I].K > 3) X.RenderPass = RP_SemiSolid; // spray and what it mirrors goes over it
		if (W[I].K == 0 || W[I].K > 3) X.Style = STY_AlphaBlend; else X.Style = STY_Translucent;
		if (W[I].K == 1 || W[I].K == 2) { X.bMeshEnviroMap = true; if (Slides < ArrayCount(Slide)) Slide[Slides++] = I; else Log("ENHANCED too many ripples"); }
		if (W[I].K > 2) X.ActorGUnlitColor = W[I].C;
		if (W[I].K > 3) X.MultiSkins[0] = Veil[W[I].K - 4]; else if (W[I].K == 3) X.MultiSkins[0] = Bank;
		if (W[I].Of == 0 && W[I].K < 4) X.VisibilityRadius = 6000;
		Wave[I] = X;
	}
	for (I = 0; I < ArrayCount(Foot); I++) Splash(I);
	for (I = 0; I < ArrayCount(Froth); I++)
	{
		Froth[I] = Spawn(class'EnhancedWave'); Froth[I].Style = STY_Translucent; Froth[I].Mesh = Mesh(DynamicLoadObject("EnhancedLake.Patch0", class'Mesh')); Age[I] = FRand();
	}
	for (I = 0; I < ArrayCount(Shown); I++) Shown[I] = Texture(DynamicLoadObject("EnhancedLake.Streak" $ I, class'Texture'));
	for (I = 0; I < ArrayCount(Streak); I++) { Streak[I] = Spawn(class'EnhancedWave'); Streak[I].Style = STY_Translucent; Streak[I].Mesh = Mesh(DynamicLoadObject("EnhancedLake.Streak", class'Mesh')); }
	for (I = 0; I < ArrayCount(Shaft); I++) { Shaft[I] = Spawn(class'EnhancedWave'); Shaft[I].Style = STY_Translucent; Shaft[I].Mesh = Mesh(DynamicLoadObject("EnhancedLake.Shaft0", class'Mesh')); Shaft[I].bHidden = true; }
	foreach AllActors(class'ZoneInfo', Z) if (Z.bWaterZone) { Z.ViewFog = vect(0,0,0); Z.ViewFlash = vect(0,0,0); }
	Murk = Spawn(class'EnhancedWave'); Murk.Style = STY_AlphaBlend; Murk.Mesh = Mesh(DynamicLoadObject("EnhancedLake.Murk0", class'Mesh')); Murk.bHidden = true;
	Motes = Spawn(class'EnhancedMotes');
	foreach AllActors(class'Enhanced', M) M.Here = -1; // what is in sight, once more
	Under = 9; // the ripples have no texture yet
}
function Splash(int I)
{
	local EnhancedSpray S;
	S = Spawn(class'EnhancedMist',,, Foot[I].P); S.Spread(Foot[I].Wide, Foot[I].Out, Foot[I].C);
	S = Spawn(class'EnhancedDrops',,, Foot[I].P); S.Spread(Foot[I].Wide, Foot[I].Out, Foot[I].C);
}
// Water is in sight where what lies under it is
function Sight(Enhanced Mod)
{
	local int I, K; local bool bHide;
	if (!bOn) return;
	for (I = 0; I < ArrayCount(W); I++)
	{
		bHide = W[I].B[0] > 0;
		for (K = 0; K < 8 && bHide && W[I].B[K] > 0; K++) bHide = Mod.Piece[W[I].B[K] - 1].bHidden;
		Wave[I].bHidden = bHide;
	}
}
// The fall as the lake shows it: where that is depends on who looks
function Reflect(int K, vector E)
{
	local vector D, S; local float Far, Up, Tall; local rotator R; local color C;
	D = E - Foot[K].P; Up = D.Z; D.Z = 0; Far = VSize(D);
	Streak[K].bHidden = Up < 5 || Far < 50 || Far > 9000 || (D Dot Foot[K].Out) < 0;
	if (Streak[K].bHidden) return;
	Tall = Foot[K].Top.Z - Foot[K].P.Z; R = rotator(D);
	S.X = Far * Tall / (Tall + Up) / 64; S.Y = Foot[K].Wide * FMax((D Dot Foot[K].Out) / Far, 0.2) / 64; S.Z = 1;
	Streak[K].SetLocation(Foot[K].P + vect(0,0,4.5) + Foot[K].Out * 30); Streak[K].SetRotation(R); Streak[K].DrawScale3D = S;
	Streak[K].MultiSkins[0] = Shown[int(Level.TimeSeconds * 9) & 7];
	S.X = 0.75 * (1 - Up / (Up + Far * 0.5)); C.R = Foot[K].C.R * S.X; C.G = Foot[K].C.G * S.X; C.B = Max(Foot[K].C.B * S.X, 1); Streak[K].ActorGUnlitColor = C; // the steeper one looks, the less it mirrors
}
// Under water: shafts of light that come and go, things that float
function Dive(vector E, float Delta)
{
	local int I; local vector P, D, Axis, Side; local float F, Top; local color C;
	Motes.SetLocation(E); Murk.SetLocation(E); Axis = Normal(vect(-0.3,0.52,0.8));
	if (E.Z < -4000) Top = -6270; else Top = -1320;
	for (I = 0; I < ArrayCount(Shaft); I++)
	{
		Life[I] -= Delta / 7;
		if (Shaft[I].bHidden || Life[I] <= 0)
		{
			Life[I] = 0.3 + 0.7 * FRand(); D = VRand(); D.Z = 0; P = E + Normal(D) * (250 + 900 * FRand()); P.Z = Top - 2;
			Shaft[I].bHidden = Region(P); if (Shaft[I].bHidden) continue;
			Shaft[I].SetLocation(P); Shaft[I].DrawScale3D = vect(1,1.2,4.5) + vect(0,1.5,1) * FRand();
		}
		D = E - Shaft[I].Location; Side = Normal(D Cross Axis); Shaft[I].SetRotation(OrthoRotation(Side Cross Axis, Side, Axis));
		F = Sin(Life[I] * 3.1416); F = F * F * 45; C.R = F; C.G = F; C.B = Max(F, 1); Shaft[I].ActorGUnlitColor = C;
	}
}
function bool Region(vector P) { return !FastTrace(P - vect(0,0,60), P - vect(0,0,10)); } // no light comes through rock
// Foam that drifts away from where a fall lands
function Drift(float Delta)
{
	local int I, K; local float A, Big; local vector P, Side; local rotator R; local color C;
	for (I = 0; I < ArrayCount(Froth); I++)
	{
		K = int(I >= ArrayCount(Froth) / 4); // most are for the wide one
		Age[I] += Delta / 7;
		if (Age[I] >= 1 || At[I] == vect(0,0,0))
		{
			Age[I] -= int(Age[I]); Side.X = -Foot[K].Out.Y; Side.Y = Foot[K].Out.X;
			At[I] = Foot[K].P + Side * (FRand() - 0.5) * Foot[K].Wide * 1.1 + Foot[K].Out * (FRand() * 50 - 10) + vect(0,0,1) * (3 + FRand());
			Go[I] = Foot[K].Out * (20 + 60 * FRand()) + Side * (FRand() - 0.5) * 50; R.Yaw = Rand(65536); Froth[I].SetRotation(R);
		}
		if (Level.TimeSeconds - Froth[I].LastRenderedTime > 1 && (I & 7) != 0) continue;
		A = Age[I]; P = At[I] + Go[I] * 7 * (A - 0.35 * A * A); Froth[I].SetLocation(P);
		Froth[I].DrawScale = (0.5 + Foot[K].Wide / 500) * (0.7 + 1.2 * A);
		Big = FMin(A * 10, 1) * Square(1 - A) * 0.8; C.R = Max(Foot[K].C.R * Big, 1); C.G = Foot[K].C.G * Big; C.B = Foot[K].C.B * Big; Froth[I].ActorGUnlitColor = C;
	}
}
function Flow(PlayerPawn Me, float Delta) // every frame
{
	local int I; local vector A, B, E; local float T; local byte U; local Texture Nix;
	if (!bOn) { Fill(); return; }
	U = byte(Me.HeadRegion.Zone.bWaterZone);
	if (U != Under)
	{
		Under = U;
		for (I = 0; I < Slides; I++) Wave[Slide[I]].Texture = Mirror(W[Slide[I]].Of);
		for (I = 0; I < ArrayCount(W); I++) if (W[I].K > 0 && W[I].K < 4) { if (U == 1) Wave[I].RenderPass = RP_SemiSolid; else Wave[I].RenderPass = RP_Auto; } // before the murk
		else if (W[I].K == 0) { if (U == 1) Wave[I].MultiSkins[0] = Texture(DynamicLoadObject("EnhancedLake.BodyUnder", class'Texture')); else Wave[I].MultiSkins[0] = Nix; }
		Murk.bHidden = U == 0; Motes.bDisabled = U == 0; for (I = 0; I < ArrayCount(Shaft); I++) Shaft[I].bHidden = true;
	}
	Drift(Delta);
	if (Me.ViewTarget != None) E = Me.ViewTarget.Location; else E = Me.Location + vect(0,0,1) * Me.EyeHeight;
	for (I = 0; I < ArrayCount(Streak); I++) Reflect(I, E);
	if (U == 1) Dive(E, Delta);
	T = Level.TimeSeconds;
	A.X = Wrap(T * 23); A.Y = Wrap(T * 9); B.X = Wrap(T * -13); B.Y = Wrap(T * 31);
	for (I = 0; I < Slides; I++)
		if (Wave[Slide[I]].LastRenderedTime > T - 0.5 || (I & 15) == (int(T * 60) & 15))
		{
			if (W[Slide[I]].K == 1) Wave[Slide[I]].SetLocation(W[Slide[I]].P + A); else Wave[Slide[I]].SetLocation(W[Slide[I]].P + B);
		}
}
function float Wrap(float X) { X = X / 512; return (X - int(X)) * 256; }
function Texture Mirror(int Of)
{
	if (Under == 1) return Texture(DynamicLoadObject("EnhancedLake.MirrorUnder", class'Texture'));
	if (Of == 0) return Texture(DynamicLoadObject("EnhancedLake.Mirror1320", class'Texture'));
	return Texture(DynamicLoadObject("EnhancedLake.Mirror" $ (6269 + Of), class'Texture'));
}
defaultproperties
{
	bHidden=True
	RemoteRole=ROLE_None
}
