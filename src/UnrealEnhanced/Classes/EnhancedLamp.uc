// Stands in for something that gives light and moves (a shot, a flash, a flare): the same light once more, for the models of the mod alone
class EnhancedLamp extends Light transient;
var Actor Of;
var float Bright; // 0..1
function Follow(Actor A)
{
	Of = A;
	if (A == None) { LightType = LT_None; Bright = 0; return; }
	SetLocation(A.Location); SetRotation(A.Rotation);
	Bright = A.LightBrightness / 255.0;
	if (A.LightType == LT_TexturePaletteOnce && A.Default.LifeSpan > 0) Bright *= Sqrt(FClamp(A.LifeSpan / A.Default.LifeSpan, 0, 1)); // ponytail: the engine reads how it fades from a palette
	LightType = LT_Steady; LightEffect = A.LightEffect; LightCone = A.LightCone;
	LightHue = A.LightHue; LightSaturation = A.LightSaturation; LightRadius = A.LightRadius; LightBrightness = Bright * 255;
}
function float Reach() { return 25 * (LightRadius + 1); }
defaultproperties
{
	bStatic=False
	bNoDelete=False
	bMovable=True
	bDynamicLight=True
	bSpecialLit=True
	LightType=LT_None
	RemoteRole=ROLE_None
}
