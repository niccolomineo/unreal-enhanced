// What only the Vortex Rikers has: lamps that swell, flicker and get switched, fog around them, sparks and steam
class EnhancedRikers extends EnhancedDecks;
#exec TEXTURE IMPORT NAME=Dark FILE="../UnrealEnhanced/Textures/Dark.png" MIPS=OFF
struct HazeIs { var vector P, C; var float Much; }; // where there is fog, of which colour
struct LeakIs { var vector P, Way; };
var array<Texture> Shown; var array<int> First, At; // pictures of the light on the models of Wane: where those of each begin, and which one it has now
var array<Light> Lit_; var array<float> Until, Level_; // the lamp of each that flickers or is switched; for the first kind, how long it stays as it is
var array<HazeIs> Haze; var array<LeakIs> Leak;
var transient bool bAir; var float Spark;
var transient Texture Polish, Grain; var transient EnhancedMirror Mirror; // that of the floors that are mirrors, and what they show
var transient Light Near[10]; var transient float Find; // the steady lamps that give most light where the player is

function Begin()
{
	local int I, K, N; local Light O; local string S; local Texture None_;
	foreach AllActors(class'Light', O) // the engine's own fog looks wrong on models: ours takes its place
		if (O.VolumeBrightness > 0) { Haze[I].P = O.Location; Haze[I].C = Hue(O.LightHue, O.LightSaturation); Haze[I].Much = O.VolumeBrightness / 128.0; O.VolumeBrightness = 0; I++; }
	for (I = 0; I < Models; I++) if (Left(A[I].N, 4) == "Pool") { Piece[I].Style = STY_Translucent; Piece[I].ScaleGlow = 0.5; Piece[I].MultiSkins[0] = Piece[I].Sprite; Piece[I].Sprite = None_; } // GLAZE of vortex.py
	for (I = 0; I < Array_Size(Wane); I++)
	{
		First[I] = N; At[I] = -1; Until[I] = 0; Level_[I] = 1;
		S = Art $ ".L" $ A[Wane[I].Of].N $ "_";
		for (K = 0; K < Wane[I].Count; K++) Shown[N++] = Texture(DynamicLoadObject(S $ K, class'Texture'));
		if (Wane[I].Kind > 0) foreach AllActors(class'Light', O) if (O.Name == Wane[I].By) Lit_[I] = O;
	}
}
// A mirror shows nothing while its texture is hidden: that one turns black and see-through instead, which comes to the same for all other surfaces, and our floors lie over the mirrors like a glaze
function Dress()
{
	local int I; local Texture None_;
	Super.Dress();
	for (I = 0; I < Array_Size(Hide); I++) if (Hide[I].N == 'Blakm_d') Polish = Hidden[I];
	if (Polish != None) { Polish.bInvisible = false; Polish.bTransparent = true; Polish.AnimCurrent = Texture'Dark'; Grain = Polish.DetailTexture; Polish.DetailTexture = None_; Mirror = new class'EnhancedMirror'; Mirror.Mod = self; Polish.PortalModifier = Mirror; }
}
function Sighted()
{
	local int I;
	for (I = 0; I < Models && Mirror != None; I++) if (!Piece[I].bHidden && Piece[I].Style == STY_Translucent) { Mirror.Floor = Box[I].Min.Z; return; }
}
event NotifyLevelChange()
{
	local Texture None_; local PortalModifier No;
	if (bOn && Polish != None) { Polish.bTransparent = false; Polish.AnimCurrent = None_; Polish.DetailTexture = Grain; Polish.PortalModifier = No; }
	Super.NotifyLevelChange();
}
function vector Hue(float H, float S) // as the engine reads it
{
	local vector C;
	if (H < 86) { C.X = (85 - H) / 85; C.Y = H / 85; } else if (H < 171) { C.Y = (170 - H) / 85; C.Z = (H - 85) / 85; } else { C.X = (H - 170) / 85; C.Z = (255 - H) / 84; }
	return C + (vect(1,1,1) - C) * (S / 255);
}
function Air()
{
	local int I;
	bAir = true;
	for (I = 0; I < Array_Size(Haze); I++) Spawn(class'EnhancedHaze',,, Haze[I].P, rot(0,0,0)).Fill(Haze[I].C, FMin(0.08 + 0.3 * Haze[I].Much, 0.13));
	for (I = 0; I < Array_Size(Leak); I++) Spawn(class'EnhancedSteam',,, Leak[I].P + Leak[I].Way * 3, rot(0,0,0)).Aim(Leak[I].Way);
}
function Stir(float Delta)
{
	local int I, K;
	if (!bAir) Air();
	Sway(); Spark -= Delta; if (Spark <= 0) Arc();
	Find -= Delta; if (Find <= 0) { Find = 0.5; Lamps(); }
	for (I = 0; I < Array_Size(Wane); I++)
	{
		switch (Wane[I].Kind)
		{
			case 0: K = int((Level.TimeSeconds / Wane[I].Period - int(Level.TimeSeconds / Wane[I].Period)) * Wane[I].Count); break;
			case 1: K = Flicker(I, Delta); break;
			default: if (Lit_[I] == None) K = 0; else K = Clamp(float(Lit_[I].LightBrightness) / Max(Lit_[I].Default.LightBrightness, 1) * (Wane[I].Count - 1) + 0.5, 0, Wane[I].Count - 1);
		}
		if (K == At[I] || Piece[Wane[I].Of].bHidden) continue;
		At[I] = K; if (Piece[Wane[I].Of].Style == STY_Translucent) Piece[Wane[I].Of].MultiSkins[0] = Shown[First[I] + K]; else Piece[Wane[I].Of].Sprite = Shown[First[I] + K];
	}
}
// A broken tube: it burns for a while, then goes off and on a few times
function int Flicker(int I, float Delta)
{
	local int K; local float Was;
	for (K = 0; K < I; K++) if (Wane[K].By == Wane[I].By) { Level_[I] = Level_[K]; return Level_[I] * (Wane[I].Count - 1) + 0.5; } // as all that it shines on
	Until[I] -= Delta; Was = Level_[I];
	if (Until[I] <= 0) { if (Was > 0.8 && FRand() < 0.4) { Level_[I] = 1; Until[I] = 0.3 + 1.2 * FRand(); } else { Level_[I] = FRand(); if (Level_[I] < 0.35) Level_[I] = 0; else if (Level_[I] > 0.7) Level_[I] = 1; Until[I] = 0.03 + 0.09 * FRand(); } }
	if (Was > 0.8 && Level_[I] == 0 && FRand() < 0.08 && Lit_[I] != None) Short(Lit_[I]);
	return Level_[I] * (Wane[I].Count - 1) + 0.5;
}
function Short(Light L) // where the tube hangs
{
	local vector P, N; local EnhancedSparks S;
	if (VSize(L.Location - Me.Location) > 1500) return;
	if (Trace(P, N, L.Location + vect(0,0,90), L.Location, false) == None) P = L.Location;
	S = Spawn(class'EnhancedSparks',,, P - vect(0,0,5), rot(0,0,0)); S.Fly(); Watch(S);
}
// Cables that were torn off: they swing a little, and now and then there is a spark at the end of one
function Sway()
{
	local int I, K; local rotator R; local float T;
	for (I = 0; I < Array_Size(Tip); I++)
	{
		K = Tip[I].Of; if (Piece[K].bHidden) continue;
		T = Level.TimeSeconds * (1.5 + 0.13 * (I % 5)) + I * 1.7;
		R.Pitch = 420 * Sin(T) * (0.6 + 0.4 * Sin(T * 0.13)); R.Roll = 330 * Sin(T * 0.83 + 1);
		Piece[K].SetRotation(R);
	}
}
function Arc()
{
	local int I, K; local EnhancedSparks S;
	Spark = 0.7 + 3 * FRand();
	if (Array_Size(Tip) == 0) return;
	I = Rand(Array_Size(Tip)); K = Tip[I].Of;
	if (Piece[K].bHidden || VSize(Tip[I].P - Me.Location) > 1500) return;
	S = Spawn(class'EnhancedSparks',,, Piece[K].Location + ((Tip[I].P - A[K].P) >> Piece[K].Rotation), rot(0,0,0)); S.Fly(); Watch(S);
}
// ---- what breaks: screens, and things of glass
function Smash(int I, vector At, vector Push, Pawn By)
{
	local int K; local EnhancedSparks S; local GlassFragments F; local EnhancedProp C; local Texture X;
	if (T[I].Of < 6) { Super.Smash(I, At, Push, By); return; }
	Broken[I] = 1; Here = -1;
	if (T[I].Of == 7) { Loosen(I); Uncover(I); foreach AllActors(class'EnhancedProp', C) if (C.Thing == I) { At = C.Location; C.Destroy(); } }
	for (K = 0; K < Models; K++)
		if (A[K].T == I + 1) { Piece[K].Free(); if (T[I].Of == 6) Away[K] = 0; else { Away[K] = 1; Piece[K].bHidden = true; } } // of a screen only the broken one is a model of its own, laid over what the wall shows
	X = Texture(DynamicLoadObject(Art $ ".FitMirror", class'Texture'));
	for (K = 0; K < 14; K++)
	{
		F = Spawn(class'GlassFragments',,, At + VRand() * 3 - Normal(Push) * 7); if (F == None) continue;
		F.Skin = X; F.Velocity = VRand() * 90 - Normal(Push) * 70 + vect(0,0,60) * FRand(); F.DrawScale = (0.03 + 0.06 * FRand()) * (1 + int(T[I].Of == 6)); F.ScaleGlow = 0.6;
	}
	if (F != None) F.PlaySound(Sound'GlassTink1', SLOT_None, 1.2,, 1200, 1.1 + 0.3 * FRand());
	if (T[I].Of == 7) return;
	S = Spawn(class'EnhancedSparks',,, At - Normal(Push) * 6, rot(0,0,0)); S.Fly(); Watch(S); S.PlaySound(Sound'BreakGlass', SLOT_None, 1.5,, 2200);
	Log("ENHANCED broke screen " $ I);
}
function Knock(vector At, float Force, Pawn By)
{
	local int I; local vector D;
	for (I = 0; I < Things; I++)
	{
		if (T[I].Of != 6 || Broken[I] == 1) continue;
		D = At - T[I].P; if (Abs(D.X) < T[I].E.X + 9 && Abs(D.Y) < T[I].E.Y + 9 && Abs(D.Z) < T[I].E.Z + 9) { Harm(I, Force * 0.08, At, vect(0,0,0), 'Crushed', By); return; }
	}
}
function Lamps()
{
	local Light L, None_; local int K, N; local float S, Best[10];
	for (K = 0; K < 10; K++) Near[K] = None_; // ponytail: this compiler dies on a plain None
	foreach RadiusActors(class'Light', L, 900, Me.Location)
	{
		if (L.LightType != LT_Steady || L.LightBrightness < 20) continue;
		S = L.LightBrightness * (1 - VSize(L.Location - Me.Location) / (25 * (L.LightRadius + 1) + 300));
		for (K = 0; K < 10; K++) if (S > Best[K]) { for (N = 9; N > K; N--) { Best[N] = Best[N - 1]; Near[N] = Near[N - 1]; } Best[K] = S; Near[K] = L; break; }
	}
}
// Shadows fall away from the lamps around, but never along the floor
function vector LightAt(Actor A)
{
	local int K; local vector D, W; local float R, F;
	W = vect(0,0,-40);
	for (K = 0; K < 10; K++)
	{
		if (Near[K] == None) break;
		D = A.Location - Near[K].Location; R = 25 * (Near[K].LightRadius + 1); F = VSize(D); if (F >= R) continue;
		W += D / FMax(F, 1) * Near[K].LightBrightness * Square(1 - F / R);
	}
	W.Z = FMin(W.Z, -Sqrt(W.X * W.X + W.Y * W.Y) * 1.1);
	return Normal(W);
}
defaultproperties
{
	Film=Texture'FilmVortex'
	Leak(0)=(P=(X=-1104,Y=580,Z=192),Way=(Z=-1))
	Leak(1)=(P=(X=-1104,Y=340,Z=192),Way=(Z=-1))
	Leak(2)=(P=(X=-704,Y=-864,Z=-16),Way=(Z=-1))
	Leak(3)=(P=(X=-720,Y=-480,Z=-48),Way=(Z=-1))
	Leak(4)=(P=(X=-2157,Y=-1199,Z=352),Way=(Z=-1))
	Leak(5)=(P=(X=-336,Y=-2016,Z=-64),Way=(Z=-1))
	Leak(6)=(P=(X=1752,Y=32,Z=-200),Way=(X=-1))
	Leak(7)=(P=(X=168,Y=-80,Z=-24),Way=(X=-0.7,Z=-0.7))
}
