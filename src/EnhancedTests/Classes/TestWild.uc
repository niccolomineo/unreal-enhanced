// Only for our own checks: fires a shot near a rabbit, a bird and a tree, and tells what the animals do. ?Pics=1: takes pictures
class TestWild extends Mutator;
var int Step; var float Wait; var PlayerPawn P; var Enhanced E; var vector Was;
function int Get(string K) { return int(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), K)); }
function Tell(string S)
{
	local NaliRabbit R; local Bird1 B; local int N, M, Run, Fast;
	foreach AllActors(class'NaliRabbit', R) { if (Step == 2) Log("TRIAL " $ R $ " " $ R.Location); N++; if (R.IsInState('Evade')) Run++; }
	foreach AllActors(class'Bird1', B) if (B.Tag == 'Resting') M++; else if (B.AirSpeed > B.Default.AirSpeed) Fast++;
	Log("TRIAL " $ S $ ": rabbits " $ N $ " running " $ Run $ ", birds out of trees " $ M $ ", others in a hurry " $ Fast $ ", moved by the wind " $ EnhancedNyLeve(E).Wild.Count);
}
function Tick(float Delta)
{
	local NaliRabbit R; local vector C;
	if (P == None) { foreach AllActors(class'PlayerPawn', P) break; foreach AllActors(class'Enhanced', E) break; return; }
	if (E == None) { Wait -= Delta; if (Wait < -2 && Step == 0) { Step = 1; foreach AllActors(class'NaliRabbit', R) Log("TRIAL without the mod " $ R $ " " $ R.Location); P.ConsoleCommand("exit"); } return; }
	if (EnhancedNyLeve(E).Wild == None) return;
	Wait -= Delta; if (Wait > 0) return;
	switch (Step++)
	{
		case 0: P.ReducedDamageType = 'All'; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); foreach AllActors(class'NaliRabbit', R) { P.SetLocation(R.Location + vect(0,0,160)); break; } Wait = 2; break;
		case 1: Tell("before the shot, weapon " $ P.Weapon); P.ViewRotation = rot(0,0,0); P.Fire(1); Wait = 0.7; break;
		case 2: Tell("just after"); Wait = 6; break;
		case 3: Tell("later"); C = E.Crown[0]; P.SetLocation(C + vect(-700,0,-150)); P.ViewRotation = rot(2500,0,0); P.SetRotation(P.ViewRotation); Wait = 2; break;
		case 4: P.Fire(1); Wait = 1.3; break;
		case 5: Tell("at a tree"); if (Get("Pics") == 1) P.ConsoleCommand("shot"); Wait = 1; break;
		case 6: if (Get("Pics") == 1) P.ConsoleCommand("shot"); Wait = 1; break;
		case 7: Log("TRIAL done"); P.ConsoleCommand("exit"); break;
	}
}
