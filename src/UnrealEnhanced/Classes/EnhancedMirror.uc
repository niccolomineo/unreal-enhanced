// What a polished floor shows: nothing that lies below it. The engine only leaves out the game's own surfaces there
class EnhancedMirror extends PortalModifier;
var EnhancedRikers Mod; var float Floor;
event bool AllowDraw(Actor Other)
{
	local EnhancedMesh M;
	M = EnhancedMesh(Other);
	return M == None || M.Mod != Mod || Mod.Box[M.Which].Max.Z > Floor + 1;
}
defaultproperties
{
	bScriptFilterActors=True
}
