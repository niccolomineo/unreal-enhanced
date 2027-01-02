// Only for our own checks: a Brute on one side of a fence, told to go straight on (?Of=149). It has to come through
class TestBrute extends Mutator;
var Enhanced E; var PlayerPawn P; var Brute B; var int N, K; var vector D; var bool bGo;
function Tick(float Delta) { if (bGo) { B.Acceleration = D * -400; B.Velocity = D * -250; B.DesiredSpeed = 1; } }
function Ask()
{
	local int I; local EnhancedSlab S; local EnhancedPost X; local Actor A;
	for (I = 0; I < ArrayCount(E.A) && E.A[I].T != N + 1; I++); A = E.Piece[I];
	Log("TRIAL fence: brute " $ B.IsBlockedBy(A) $ " player " $ P.IsBlockedBy(A)); A.bWorldGeometry = false; Log("TRIAL fence that is no world: brute " $ B.IsBlockedBy(A) $ " player " $ P.IsBlockedBy(A)); A.bWorldGeometry = true;
	foreach AllActors(class'EnhancedSlab', S) break; Log("TRIAL slab: brute " $ B.IsBlockedBy(S) $ " player " $ P.IsBlockedBy(S));
	foreach AllActors(class'EnhancedPost', X) break; Log("TRIAL post: brute " $ B.IsBlockedBy(X) $ " player " $ P.IsBlockedBy(X));
}
auto state Testing
{
Begin:
	Sleep(1);
	foreach AllActors(class'Enhanced', E) break;
	foreach AllActors(class'PlayerPawn', P) break;
	P.ReducedDamageType = 'All'; N = int(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Of"));
	if (E.T[N].E.X < E.T[N].E.Y) D = vect(1,0,0); else D = vect(0,1,0);
	P.SetLocation(E.T[N].P + D * 100 + (D Cross vect(0,0,1)) * 260 + vect(0,0,30)); P.ViewRotation = rotator(E.T[N].P - P.Location); P.SetRotation(P.ViewRotation);
	B = Spawn(class'Brute',,, E.T[N].P + D * 200 + vect(0,0,30), rotator(-D));
	Log("TRIAL there is " $ B); Sleep(1.5); B.GotoState(''); B.SetPhysics(PHYS_Walking); Ask(); bGo = true;
	for (K = 0; K < 30; K++)
	{
		Sleep(0.1);
		if (K % 3 == 0) Log("TRIAL after " $ K * 0.1 $ " brute " $ ((B.Location - E.T[N].P) Dot D) $ " broken " $ E.Broken[N] $ " speed " $ VSize(B.Velocity) $ " physics " $ B.Physics $ " base " $ B.Base $ " at " $ B.Location);
		if (K % 6 == 5) P.ConsoleCommand("shot");
	}
	P.ConsoleCommand("exit");
}
