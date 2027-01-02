// What only NyLeve's Falls have: lakes and falls, wind, what lives there
class EnhancedNyLeve extends EnhancedPlaces;
var EnhancedWater Water; var EnhancedWild Wild;
function Begin()
{
	local Actor O;
	foreach AllActors(class'Actor', O)
		if (O.bStatic && O.Mesh != None) switch (O.Mesh.Name) { case 'Tree5M': case 'Tree7M': case 'Plant3M': case 'Plant4M': case 'Plant5M': case 'Plant6M': case 'Plant7M': case 'SeaWeedM': O.bHidden = true; }
	Water = Spawn(class'EnhancedWater');
	Wild = Spawn(class'EnhancedWild'); Wild.Mod = self; Ears.Wild = Wild;
}
function Stir(float Delta) { Water.Flow(Me, Delta); }
function Sighted() { Water.Sight(self); }
defaultproperties
{
	Film=Texture'FilmNyLeve'
}
