// The key that grabs (G) asks here first: it gets hold of our things, of bodies, and of what the game finds too heavy
class EnhancedGrab extends GameRules;
var Enhanced Mod;
function bool CanGrab(Pawn P)
{
	return P.CarriedDecoration != None || !P.CanInteractWithWorld() || !Mod.Take(P); // false = done
}
defaultproperties
{
	bHandleGrab=True
}
