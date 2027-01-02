// The colour grade of the level, laid over the finished picture.
// No blur while the eye turns: the Mac's renderer draws a picture read back from the screen without transparency and with red and blue swapped
class EnhancedFilm extends HudOverlay transient;
#exec TEXTURE IMPORT NAME=FilmNyLeve FILE="../UnrealEnhanced/Textures/FilmNyLeve.png" MIPS=OFF
#exec TEXTURE IMPORT NAME=FilmVortex FILE="../UnrealEnhanced/Textures/FilmVortex.png" MIPS=OFF
var Enhanced Mod;
simulated event PostRender(Canvas C)
{
	local byte S; local color Before, White;
	if (Mod == None || Mod.Film == None) return;
	S = C.Style; Before = C.DrawColor; C.bNoSmooth = false; White.R = 255; White.G = 255; White.B = 255; White.A = 255;
	C.DrawColor = White; C.Style = 4; C.SetPos(0, 0); C.DrawTile(Mod.Film, C.ClipX, C.ClipY, 0, 0, 256, 256);
	C.Style = S; C.DrawColor = Before; C.SetPos(0, 0);
}
defaultproperties
{
	bPreRender=False
	bPostRender=True
}
