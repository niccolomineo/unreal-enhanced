// Only for our own checks: does the fog of a level cover our models too? A plate as those are drawn, near and far, in the fog of Vortex Rikers (?At=x,y,z,yaw)
class TestFog extends Mutator;
var PlayerPawn P; var float Wait; var int Step; var vector At; var rotator R; var string S;
function float Cut() { local int I; local string V; I = InStr(S, ","); if (I < 0) { V = S; S = ""; } else { V = Left(S, I); S = Mid(S, I + 1); } return float(V); }
function Put(float Far, bool bDark) { local Actor M; M = Spawn(class'CalMesh',,, At + vector(R) * Far + vect(0,0,-60) + (vector(R) Cross vect(0,0,1)) * (80 - 160 * int(bDark)), R); M.bUnlit = !bDark; M.ScaleGlow = 2; Log("TRIAL plate " $ M $ " " $ Far); }
function Tick(float Delta)
{
	if (P == None) { foreach AllActors(class'PlayerPawn', P) break; if (P == None) return; P.bHidden = true; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); P.ReducedDamageType = 'All'; S = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "At"); At.X = Cut(); At.Y = Cut(); At.Z = Cut(); R.Yaw = Cut(); }
	if (P.Weapon != None) P.Weapon.bHideWeapon = true; if (P.myHUD != None) { P.myHUD.HudMode = 5; P.myHUD.Crosshair = 99; } P.ProgressTimeOut = 0;
	P.SetLocation(At - vect(0,0,1) * P.EyeHeight); P.ViewRotation = R; P.SetRotation(R); P.Velocity = vect(0,0,0);
	Wait += Delta; if (Wait < 2) return;
	Wait = 0;
	switch (Step++)
	{
		case 0: case 2: P.ConsoleCommand("shot"); break;
		case 1: Put(150, false); Put(300, false); Put(500, false); Put(800, false); Put(150, true); Put(300, true); Put(500, true); break;
		case 3: P.ConsoleCommand("exit"); break;
	}
}
