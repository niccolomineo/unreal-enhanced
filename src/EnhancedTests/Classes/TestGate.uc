// Breaks a wall (?Wall=n) and looks whether shots, rockets and creatures pass through it, both ways
class TestGate extends Mutator;
var Enhanced E; var PlayerPawn P; var float T; var int Step; var Pawn Who; var vector In, Out, Was; var bool bThrough;
function int Get(string K) { return int(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), K)); }
function Put(Actor A, vector At) { A.bCollideWorld = true; if (!A.SetLocation(At)) Log("TRIAL cannot stand at " $ At); }
function float Side(vector At) { return (At - E.H[Get("Wall")].P) Dot E.H[Get("Wall")].Out; }
function Tick(float Delta)
{
	local int I; local vector At, N, Way; local Actor O; local Rocket R; local EnhancedGate G; 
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
		Put(P, In); Who = Spawn(class'Nali',,, Out); Who.Health = 1000; Log("TRIAL wall " $ I $ " target " $ Who $ " at " $ Side(Who.Location) $ ", shooter at " $ Side(P.Location));
		foreach AllActors(class'EnhancedGate', G) Log("TRIAL gate at " $ Side(G.Location) $ " z " $ G.Location.Z $ " ways " $ G.Paths[0] $ " " $ G.Paths[1] $ " " $ G.Paths[2] $ " " $ G.Paths[3]);
		Way = Normal(Who.Location - P.Location); O = P.TraceShot(At, N, P.Location + Way * 5000, P.Location);
		Log("TRIAL shot stops on " $ O $ " at " $ Side(At)); if (O != None) O.TakeDamage(40, P, At, Way * 100, 'shot');
		Log("TRIAL health after the shot " $ Who.Health); Who.TakeDamage(40, P, At, Way * 100, 'shot'); Log("TRIAL health after one without a wall " $ Who.Health);
		R = Spawn(class'Rocket', P,, P.Location + Way * 20, rotator(Way)); Step = 2; T = 0;
	}
	else if (Step == 2 && T > 1)
	{
		Log("TRIAL health after the rocket " $ Who.Health); Who.Destroy();
		Put(P, Out); Who = Spawn(class'Nali',,, In); Who.Health = 1000; Way = Normal(Who.Location - P.Location);
		O = P.TraceShot(At, N, P.Location + Way * 5000, P.Location); if (O != None) O.TakeDamage(40, P, At, Way * 100, 'shot'); Log("TRIAL inwards: on " $ O $ ", health after the shot " $ Who.Health);
		R = Spawn(class'Rocket', P,, P.Location + Way * 20, rotator(Way)); Step = 3; T = 0;
	}
	else if (Step == 3 && T > 1)
	{
		Log("TRIAL health after the rocket " $ Who.Health); Who.Destroy();
		Who = Spawn(class'SkaarjWarrior',,, In); Was = Who.Location; Put(P, Out + E.H[I].Out * 150); ScriptedPawn(Who).SetEnemy(P); Who.Enemy = P; Who.GotoState('Hunting'); Step = 4; T = 0;
		Log("TRIAL hunter " $ Who $ " at " $ Side(Who.Location) $ ", way " $ Who.FindPathToward(P));
	}
	else if (Step == 4 || Step == 5)
	{
		if (Who != None && int(T * 2) != int((T - Delta) * 2)) Log("TRIAL hunter at " $ int(Side(Who.Location)) $ " " $ Who.GetStateName() $ " to " $ Who.MoveTarget);
		if (Who != None && !bThrough && (Side(Who.Location) > E.H[I].Deep) == (Step == 4)) { bThrough = true; Log("TRIAL the hunter got through after " $ T $ " s"); }
		if (T > 7 || bThrough && T > 2)
		{
			if (Step == 5) { Log("TRIAL gate done"); P.ConsoleCommand("exit"); Step = 6; return; }
			Put(P, In - E.H[I].Out * 60); Who.Destroy(); Who = Spawn(class'SkaarjWarrior',,, Out + E.H[I].Out * 60); Who.Enemy = P; Who.GotoState('Hunting'); bThrough = false; Step = 5; T = 0;
		}
	}
}
