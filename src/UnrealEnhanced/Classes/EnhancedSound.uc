// What the level sounds like: an echo that fits where one stands, and birds, crickets, leaves, drops and creaking wood around
class EnhancedSound extends Info;
var Enhanced Mod; var PlayerPawn Me; var EnhancedWild Wild;
var EnhancedRoom Room[2]; var int Now, Ray; // the game looks at a zone's echo only when one gets there, so there are two to go back and forth between
var float Wall[64]; var byte Made[64]; var vector Hit[64]; var bool bAll, bDull; // what is around: how far, and made of what; 0 = sky
var float Open, Mean; var int Of, OldOf; // under how much sky, how far the walls are, and what most of them are made of
var float Soon, Next, Hushed;
var EnhancedVoice Cricket[2], Leaves[2]; var float Loud[2];
var int Grass[256]; var int Lawns;
var ZoneInfo Water[8]; var int Waters;

function Start()
{
	local int I; local ZoneInfo Z;
	for (I = 0; I < Mod.Models && Lawns < ArrayCount(Grass); I++) if (Left(Mod.A[I].N, 4) == "Gras") Grass[Lawns++] = I;
	foreach AllActors(class'ZoneInfo', Z) if (Z.bWaterZone && Waters < ArrayCount(Water)) Water[Waters++] = Z;
	for (I = 0; I < 2 && Lawns > 0; I++)
	{
		Cricket[I] = Spawn(class'EnhancedVoice'); Cricket[I].Loop(Get("AmbOutside.Looping.cricket" $ (I + 1)), 2200, 0);
		Leaves[I] = Spawn(class'EnhancedVoice'); Leaves[I].Loop(Sound'Rustle', 1500, 0);
	}
	Level.FootprintManager = class'EnhancedSteps';
}
function Sound Get(string S) { return Sound(DynamicLoadObject(S, class'Sound')); }
function Listen(PlayerPawn P) // rooms have to come after the player
{
	local int I;
	Me = P;
	for (I = 0; I < 2; I++) { if (Room[I] != None) Room[I].Destroy(); Room[I] = Spawn(class'EnhancedRoom'); Room[I].Me = Me; Room[I].Ears = self; }
	bAll = false; Ray = 0; OldOf = -1;
}
function Tick(float Delta)
{
	local int I; local float F;
	if (Mod.Me == None) return;
	if (Mod.Me != Me) Listen(Mod.Me);
	// The game dulls what is heard under water by the fog there. We took that away, as it hides the lake bed: it comes back after the player has looked for it
	if (bDull) { bDull = false; for (I = 0; I < Waters; I++) Water[I].ViewFog = vect(0,0,0); }
	for (I = 0; I < 4; I++) Measure();
	if (!bAll) return;
	Soon -= Delta; if (Soon <= 0) { Soon = 0.4; Choose(); if (Lawns > 0) Settle(); }
	Next -= Delta; if (Next <= 0) Happen();
	for (I = 0; I < 2; I++) // crickets fall silent when someone comes near or shoots
	{
		if (Cricket[I] == None || Cricket[I].SoundVolume == 0 && Loud[I] == 0) continue;
		F = Cricket[I].SoundVolume; if (F > Loud[I]) F = FMax(Loud[I], F - 300 * Delta); else if (FRand() < Delta * 8) F = FMin(Loud[I], F + 2); Cricket[I].SoundVolume = F;
	}
	for (I = 0; I < 2; I++) if (Wild != None && !Leaves[I].bHidden) Leaves[I].SoundVolume = 30 + 90 * FMax(0, Wild.Gust(Leaves[I].Location) - 0.3);
}
function Dull() { local int I; if (bDull || !Me.HeadRegion.Zone.bWaterZone) return; bDull = true; for (I = 0; I < Waters; I++) Water[I].ViewFog = vect(0.3,0.3,0.3); }
function Measure()
{
	local vector D, N, H, E; local float U, F; local Texture T; local int Flags; local Actor A; local bool bHit;
	U = 1 - (2 * Ray + 1) / 64.0; F = Sqrt(1 - U * U); D.X = F * Cos(2.39996 * Ray); D.Y = F * Sin(2.39996 * Ray); D.Z = U;
	E = Me.Location + vect(0,0,1) * Me.EyeHeight; H = E + D * 5000;
	bHit = Me.TraceSurfHitInfo(E, E + D * 5000, H, N, T, Flags, vect(0,0,0), A, TRACE_Level);
	if (!bHit || (Flags & PF_FakeBackdrop) != 0) { Wall[Ray] = 5000; Made[Ray] = 0; }
	else { Wall[Ray] = VSize(H - E); Made[Ray] = class'EnhancedSteps'.Static.Of(T); }
	Hit[Ray] = H - D * 8;
	if (++Ray == 64) { Ray = 0; bAll = true; }
}
function Choose()
{
	local int I, N[12], K; local float S; local EnhancedRoom R;
	Open = 0; S = 0;
	for (I = 0; I < 64; I++) { if (Made[I] == 0) Open += 1 / 64.0; else { S += Wall[I]; N[Made[I]]++; } }
	Mean = S / FMax(64 - 64 * Open, 1);
	N[1] += N[2] + N[5]; N[2] = 0; N[5] = 0; N[11] = 0;
	K = 1; for (I = 3; I < 5; I++) if (N[I] > N[K]) K = I;
	if (Open > 0.12) K = 0;
	Of = K;
	if (Me.HeadRegion.Zone.bWaterZone) { Room[0].bHeard = false; Room[1].bHeard = false; OldOf = -1; return; } // that has one of its own
	R = Room[1 - Now]; R.Shape(K, Mean, Open);
	if (K == OldOf && R.EFXAmbients == Room[Now].EFXAmbients && Abs(R.MasterGain - Room[Now].MasterGain) < 40) return;
	Room[Now].bHeard = false; Now = 1 - Now; R.bHeard = true; OldOf = K;
}

// ---- loops

function Settle()
{
	local int I, K, N; local vector P; local float D, Best;
	for (I = 0; I < 2; I++)
	{
		D = VSize(Cricket[I].Location - Me.Location);
		if (D > 1900 || Loud[I] == 0 && D > 400)
		{
			Loud[I] = 0;
			if (Of == 0 && Cricket[I].SoundVolume == 0) for (N = 0; N < 12; N++)
			{
				P = Mod.A[Grass[Rand(Lawns)]].P; D = VSize(P - Me.Location);
				if (D > 500 && D < 1500 && VSize(P - Cricket[1 - I].Location) > 700) { Cricket[I].SetLocation(P + vect(0,0,20)); Loud[I] = 60 + Rand(30); break; }
			}
		}
		else if (D < 260 || Level.TimeSeconds < Hushed) Loud[I] = 0;
		else if (Loud[I] == 0) Loud[I] = 60 + Rand(30);
	}
	for (K = 0; K < 2; K++) // leaves: the two nearest trees
	{
		Best = 1000;
		for (I = 0; I < Mod.Crowns; I++)
		{
			D = VSize(Mod.Crown[I] - Me.Location);
			if (D < Best && (K == 0 || Mod.Crown[I] != Leaves[0].Location)) { Best = D; P = Mod.Crown[I]; }
		}
		Leaves[K].bHidden = Best == 1000; if (Best == 1000) Leaves[K].SoundVolume = 0; else if (Leaves[K].Location != P) Leaves[K].SetLocation(P);
	}
}

// ---- now and then

function Say(string S, vector P, float Loudness, float Reach, float Pitch)
{
	local EnhancedVoice V;
	V = Spawn(class'EnhancedVoice',,, P); if (V == None) return;
	V.LifeSpan = 6; V.PlaySound(Get(S), SLOT_None, Loudness, false, Reach, Pitch);
}
function Happen()
{
	local int I, N; local vector P; local string S;
	Next = 5 + 8 * FRand();
	if (Me.HeadRegion.Zone.bWaterZone) return;
	I = Rand(64); P = Hit[I];
	if (Of == 0)
	{
		if (Level.TimeSeconds < Hushed + 10 || Mod.Crowns == 0) return;
		for (N = 0; N < 20; N++) { P = Mod.Crown[Rand(Mod.Crowns)]; if (VSize(P - Me.Location) > 500 && VSize(P - Me.Location) < 3500) break; }
		if (N == 20) return;
		switch (Rand(9)) { case 0: S = "bird50"; break; case 1: S = "bird51"; break; case 2: S = "bird60"; break; case 3: S = "bird61"; break; case 4: S = "bird70"; break; case 5: S = "bird80"; break; case 6: S = "bird90"; break; case 7: S = "owl3"; break; default: S = "owl4"; }
		Say("AmbOutside.OneShot." $ S, P, 0.45, 3200, 0.9 + 0.2 * FRand());
	}
	else if (Of == 1) { if (Mean < 250) return; Next = 1 + 5 * FRand(); Say("AmbAncient.OneShot.drip06", P, 0.35, 1100, 0.8 + 0.5 * FRand()); }
	else if (Wall[I] < 60 || Wall[I] > 900) Next = 1;
	else if (Of == 3) { Next = 9 + 14 * FRand(); Say("AmbAncient.OneShot.mcreak" $ (1 + Rand(7)), P, 0.3, 1300, 0.6 + 0.3 * FRand()); }
	else { Next = 12 + 18 * FRand(); Say("AmbAncient.OneShot.wcreak" $ (2 + Rand(2)), P, 0.25, 900, 0.8 + 0.3 * FRand()); }
}
defaultproperties
{
}
