// Only for our own checks: what a modulated surface does to what is behind it. Two pictures of one place, the second through eight greys from 31 to 255, side by side. Then the same plate as our models are drawn, with ScaleGlow 1, 2, 3, 4 and 6
class TestTone extends Mutator;
var PlayerPawn P; var float Wait; var int Step; var Actor M; var float Glows[5]; var color Q;
function Tick(float Delta)
{
	local vector D;
	if (P == None) { foreach AllActors(class'PlayerPawn', P) break; if (P == None) return; P.bHidden = true; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); P.ReducedDamageType = 'All'; }
	if (P.Weapon != None) P.Weapon.bHideWeapon = true; if (P.myHUD != None) { P.myHUD.HudMode = 5; P.myHUD.Crosshair = 99; } P.ProgressTimeOut = 0;
	P.SetLocation(vect(5950,-8400,-1130)); P.ViewRotation = rot(-9000,20000,0); P.SetRotation(P.ViewRotation); P.Velocity = vect(0,0,0);
	Wait += Delta; if (Wait < 2) return;
	Wait = 0;
	switch (Step++)
	{
		case 0: case 2: P.ConsoleCommand("shot"); break;
		case 3: case 5: case 7: case 9: case 11: M.Destroy(); D = vector(P.ViewRotation); M = Spawn(class'CalMesh',,, P.Location + vect(0,0,1) * P.EyeHeight + D * 95 - Normal(vect(0,0,1) Cross D) * 80 - (D Cross Normal(vect(0,0,1) Cross D)) * 20, rotator(D)); M.ScaleGlow = Glows[Step / 2 - 2]; if (Step == 12) { M.ScaleGlow = 2; Q.R = 255; Q.G = 128; Q.B = 64; M.ActorGUnlitColor = Q; } if (Step == 10) { M.ScaleGlow = 2; Q.R = 255; Q.G = 128; Q.B = 64; M.ActorRenderColor = Q; } break;
		case 4: case 6: case 8: case 10: case 12: P.ConsoleCommand("shot"); break;
		case 1: D = vector(P.ViewRotation); M = Spawn(class'CalPlate',,, P.Location + vect(0,0,1) * P.EyeHeight + D * 95 - Normal(vect(0,0,1) Cross D) * 80 - (D Cross Normal(vect(0,0,1) Cross D)) * 20, rotator(D)); Log("TRIAL plate " $ M $ " " $ M.Mesh); break;
		case 13: P.ConsoleCommand("exit"); break;
	}
}
defaultproperties
{
	Glows(0)=1
	Glows(1)=2
	Glows(2)=3
	Glows(3)=4
	Glows(4)=6
}
