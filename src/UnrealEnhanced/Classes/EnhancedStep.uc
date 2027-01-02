// Takes someone through a hole in a wall, in a quarter of a second
class EnhancedStep extends Actor;
var Pawn Who; var vector From, To; var float Left; var EPhysics Was;
function Take(Pawn P, vector Goal)
{
	Who = P; From = P.Location; To = Goal; Left = 1; Was = P.Physics;
	P.bCollideWorld = false; P.SetPhysics(PHYS_None);
}
function Tick(float Delta)
{
	if (Who == None || Who.bDeleteMe) { Destroy(); return; }
	Left = FMax(Left - Delta * 4, 0);
	if (Who.Health <= 0) Left = 0;
	Who.SetLocation(To + (From - To) * Left);
	if (Left > 0) return;
	Who.bCollideWorld = true;
	if (PlayerPawn(Who) != None || Who.Health <= 0) Was = PHYS_Falling;
	Who.SetPhysics(Was);
	Destroy();
}
defaultproperties
{
	bHidden=True
	RemoteRole=ROLE_None
}
