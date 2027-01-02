// What is alive hears shots: birds fly off, some out of the trees, rabbits run, fish scatter. And the wind that moves leaves and grass
class EnhancedWild extends Info;
var Enhanced Mod;
var float Calm, Quiet, Hush, Blown;
var float Left[256]; // when the birds of each tree left it
var EnhancedMesh Near[128]; var int Count; // what the wind moves, around the player

function Tick(float Delta)
{
	local PlayerPawn Me; local Bird1 B;
	Me = Mod.Me; if (Me == None) return;
	Calm -= Delta;
	if (Me.Weapon != None && Me.Weapon.bPointing && Calm <= 0) { Calm = 0.4; Hear(Me.Location, Me); }
	Quiet -= Delta;
	if (Quiet <= 0)
	{
		Quiet = 0.5;
		foreach AllActors(class'Bird1', B)
		{
			if (B.AirSpeed > B.Default.AirSpeed && !B.IsInState('movetogoal')) B.AirSpeed = FMax(B.Default.AirSpeed, B.AirSpeed - B.Default.AirSpeed * 0.05); // it calms down again
			if (B.Tag == 'Resting' && B.LifeSpan < 50 && (VSize(B.Location - Me.Location) > 7000 || !B.PlayerCanSeeMe())) B.Destroy();
		}
		Gather();
	}
	Blow(Delta);
}

// ---- wind

function Gather()
{
	local int I, N; local EnhancedMesh M; local float Far;
	N = Count; Count = 0;
	for (I = 0; I < Mod.Greens && Count < ArrayCount(Near); I++)
	{
		M = Mod.Piece[Mod.Green[I]];
		if (!M.bHidden && VSize(M.Location - Mod.Me.Location) < 2000) Near[Count++] = M;
	}
}
function float Gust(vector P) { return 0.55 + 0.45 * Sin(Blown * 0.37 - P.X * 0.0011); }
function Blow(float Delta)
{
	local int I; local float S, G; local vector P, To;
	Blown += Delta;
	for (I = 0; I < Count; I++) // ponytail: every piece moves as one, by a unit or so; each leaf by itself would take a shader
	{
		P = Near[I].Location; S = Blown * 2.3 - (P.X + P.Y * 0.6) * 0.004 + I * 0.7;
		G = Gust(P);
		To.X = (Sin(S) + 0.5) * G * 1.3; To.Y = Sin(S * 0.73 + 1) * G * 0.9; To.Z = Sin(S * 1.31) * G * 0.35;
		Near[I].PrePivot = To;
	}
}

// ---- shots

function Hear(vector At, Pawn By)
{
	local Pawn P; local NaliRabbit R; local Bird1 B; local BiterFish F; local vector To;
	Mod.Ears.Hushed = Level.TimeSeconds + 6;
	foreach RadiusActors(class'Pawn', P, 2600, At)
	{
		if (P.Health <= 0 || P == By) continue;
		R = NaliRabbit(P); B = Bird1(P); F = BiterFish(P);
		if (R != None) { if (!R.IsInState('Evade')) { R.Enemy = By; R.GotoState('Evade', 'Begin'); } }
		else if (B != None) { if (B.Tag != 'Resting' && (B.IsInState('meander') || B.IsInState('circle'))) Fly(B, WayOut(B.Location, At, 1400, 0.3), 1.8); }
		else if (F != None && F.Region.Zone.bWaterZone && VSize(F.Location - At) < 1000)
		{
			To = Normal(F.Location - At + vect(0,0,1)) + vect(1,0,0) * (FRand() - 0.5) + vect(0,1,0) * (FRand() - 0.5); To.X *= 260; To.Y *= 260; To.Z *= 60; To += F.Location;
			if (FastTrace(To, F.Location)) { F.Velocity = Normal(To - F.Location) * 420; F.Destination = To; F.Focus = To; }
		}
	}
	TakeFlight(At);
}
// Away from there and upwards, whichever way is open
function vector WayOut(vector From, vector Noise, float Far, float Steep)
{
	local vector Away, D, To; local float Turn; local int I;
	Away = From - Noise; Away.Z = 0; if (VSize(Away) > 1) Away = Normal(Away); else Away = vect(1,0,0);
	for (I = 0; I < 12; I++)
	{
		Turn = (FRand() - 0.5) * (0.8 + 0.45 * I);
		D.X = Away.X * Cos(Turn) - Away.Y * Sin(Turn); D.Y = Away.X * Sin(Turn) + Away.Y * Cos(Turn); D.Z = Steep + 0.12 * I * FRand();
		To = From + D * Far * (1 - 0.06 * I);
		if (FastTrace(To, From)) return To;
	}
	return From + vect(0,0,300);
}
function Fly(Bird1 B, vector To, float Haste)
{
	B.AirSpeed = B.Default.AirSpeed * Haste; B.Velocity = Normal(To - B.Location) * B.AirSpeed * 0.6;
	B.Destination = To; B.Focus = To; B.MoveTimer = VSize(To - B.Location) / B.AirSpeed + 0.5; B.LoopAnim('Flight', 1.7 + 0.6 * FRand());
}
function TakeFlight(vector At)
{
	local int I, K, N, Which; local float S, Best; local vector Way, Crown, From, To, Mine; local Bird1 B;
	if (Level.TimeSeconds < Hush) return;
	Way = vector(Mod.Me.ViewRotation);
	for (K = 0; K < 2; K++) // the nearest ones, those in view first
	{
		Best = 1e9; Which = -1;
		for (I = 0; I < ArrayCount(Mod.Crown) && I < ArrayCount(Left); I++)
		{
			S = VSize(Mod.Crown[I] - At);
			if (S > 2600 || Left[I] > 0 && Level.TimeSeconds < Left[I] + 90) continue;
			S -= 900 * (Normal(Mod.Crown[I] - Mod.Me.Location) Dot Way);
			if (S < Best) { Best = S; Which = I; }
		}
		if (Which < 0) return;
		Hush = Level.TimeSeconds + 5; Left[Which] = Level.TimeSeconds; Crown = Mod.Crown[Which];
		To = WayOut(Crown, At, 1900, 1); // up, to be seen against the sky
		for (N = 3 + Rand(4); N > 0; N--)
		{
			From = Crown + (VRand() * 110); Mine = To + VRand() * 400;
			B = Spawn(class'Bird1',, 'Resting', From, rotator(To - From));
			if (B == None) continue;
			B.SetCollision(true, false, false); B.LifeSpan = 60; B.DrawScale *= 0.8 + 0.35 * FRand();
			B.CircleCenter = Mine; B.CircleRadius = 1100; B.GotoState('meander', 'wander'); B.SetPhysics(PHYS_Flying); // there it goes on flying about, until nobody looks
			Fly(B, Mine, 1.7 + 0.8 * FRand());
		}
	}
}
defaultproperties
{
	RemoteRole=ROLE_None
}
