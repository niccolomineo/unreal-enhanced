// Breaks a wall (?Wall=n; ?Far=n: how deep in the room the player waits) and looks whether shots, rockets and creatures pass through it, both ways
class TestGate extends Mutator;
var Enhanced E; var PlayerPawn P; var float T; var int Step, Health; var Pawn Who; var vector In, Out, Was; var bool bThrough, bShot;
function int Get(string K) { return int(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), K)); }
function Put(Actor A, vector At) // there, or as near as there is room
{
	local int I;
	A.bCollideWorld = true;
	for (I = 0; I < 17; I++) if (A.SetLocation(At + vector(rot(0,8192,0) * I) * 40 * ((I + 7) / 8))) return;
	Log("TRIAL cannot stand at " $ At);
}
function Shoot(string Way)
{
	local vector At, N, To; local Actor O; local int Had;
	To = Normal(Who.Location - P.Location); O = P.TraceShot(At, N, P.Location + To * 5000, P.Location); Log("TRIAL from " $ P.Location $ " to " $ Who.Location); Had = Who.Health;
	if (O != None) O.TakeDamage(40, P, At, To * 100, 'shot');
	Log("TRIAL " $ Way $ ": the shot meets " $ O $ " at " $ Side(At) $ " and takes " $ Had - Who.Health $ " off the target; a rocket follows");
	Spawn(class'Rocket', P,, P.Location + To * 20, rotator(To)); bShot = true; Health = Who.Health;
}
function float Side(vector At) { return (At - E.H[Get("Wall")].P) Dot E.H[Get("Wall")].Out; }
function Tick(float Delta)
{
	local int I; local EnhancedGate G; 
	if (E == None) { foreach AllActors(class'Enhanced', E) break; foreach AllActors(class'PlayerPawn', P) break; return; }
	T += Delta; I = Get("Wall");
	if (Step == 0 && T > 1)
	{
		E.Harm(E.H[I].T - 1, 1000, E.H[I].P + vect(0,0,45), E.H[I].Out * 1000, 'Exploded', P);
		In = E.H[I].P - E.H[I].Out * 75 + vect(0,0,50); Out = E.H[I].P + E.H[I].Out * (E.H[I].Deep + 150) + vect(0,0,50);
		P.ReducedDamageType = 'All'; Step = 1; T = 0;
	}
	else if (Step == 1 && T > 1.5) // a shot and a rocket outwards
	{
		Put(P, In); Who = Spawn(class'Nali',,, Out); Who.Health = 1000; Who.GotoState(''); Who.SetPhysics(PHYS_None); Log("TRIAL wall " $ I $ " target " $ Who $ " at " $ Side(Who.Location) $ ", shooter at " $ Side(P.Location));
		foreach AllActors(class'EnhancedGate', G) Log("TRIAL gate at " $ Side(G.Location) $ " z " $ G.Location.Z $ " ways " $ G.Paths[0] $ " " $ G.Paths[1] $ " " $ G.Paths[2] $ " " $ G.Paths[3]);
		bShot = false; Step = 2; T = 0;
	}
	else if ((Step == 2 || Step == 3) && !bShot && T > 0.3) { if (Step == 2) Shoot("outwards"); else Shoot("inwards"); }
	else if (Step == 2 && T > 1.3)
	{
		Log("TRIAL the rocket takes " $ Health - Who.Health); Who.Destroy();
		Put(P, Out); Who = Spawn(class'Nali',,, In); Who.Health = 1000; Who.GotoState(''); Who.SetPhysics(PHYS_None); bShot = false; Step = 3; T = 0;
	}
	else if (Step == 3 && T > 1.3)
	{
		Log("TRIAL the rocket takes " $ Health - Who.Health); Who.Destroy();
		Who = Spawn(class'SkaarjWarrior',,, In); Was = Who.Location; Put(P, Out + E.H[I].Out * 150); ScriptedPawn(Who).SetEnemy(P); Who.Enemy = P; Who.GotoState('Hunting'); Step = 4; T = 0;
		Log("TRIAL hunter " $ Who $ " at " $ Side(Who.Location) $ ", way " $ Who.FindPathToward(P));
	}
	else if (Step == 4 || Step == 5)
	{
		if (Who != None && int(T * 2) != int((T - Delta) * 2)) Log("TRIAL hunter at " $ int(Side(Who.Location)) $ " " $ Who.GetStateName() $ " to " $ Who.MoveTarget);
		if (Who != None && !bThrough && (Side(Who.Location) > E.H[I].Deep) == (Step == 4)) { bThrough = true; Log("TRIAL the hunter got through after " $ T $ " s"); }
		if (T > 6 || bThrough && T > 1.5)
		{
			if (Step == 5) { Log("TRIAL gate done"); P.ConsoleCommand("exit"); Step = 6; return; }
			Put(P, In - E.H[I].Out * Max(60, Get("Far"))); Log("TRIAL now from outside, towards " $ Side(P.Location)); Who.Destroy(); Who = Spawn(class'SkaarjWarrior',,, Out + E.H[I].Out * 60); Who.Enemy = P; Who.GotoState('Hunting'); bThrough = false; Step = 5; T = 0;
		}
	}
}
