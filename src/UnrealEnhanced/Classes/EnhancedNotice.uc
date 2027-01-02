// Hears of everything that comes into the level, to know what gives light and what is alive, or was
class EnhancedNotice extends SpawnNotify transient;
var Enhanced Mod;
event Actor SpawnNotification(Actor A)
{
	if (Mod != None && (A.IsA('Projectile') || A.IsA('Effects') || A.IsA('Light') || A.IsA('Pickup') || A.IsA('Fragment'))) Mod.Watch(A);
	if (Mod != None && (A.IsA('Pawn') || A.IsA('Carcass')) && Mod.News < ArrayCount(Mod.Fresh)) Mod.Fresh[Mod.News++] = A;
	return A;
}
defaultproperties
{
	ActorClass=Class'Actor'
	RemoteRole=ROLE_None
}
