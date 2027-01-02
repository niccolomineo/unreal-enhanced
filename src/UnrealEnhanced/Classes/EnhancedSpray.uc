// What a fall throws up where it lands
class EnhancedSpray extends XSpriteEmitter transient;
function Spread(float Wide, vector Out, color C);
function FloatRange R(float A, float B) { local FloatRange X; X.Min = A; X.Max = B; return X; }
function Along(float Wide, vector Out, float Half) // in a strip under the fall
{
	BoxLocation.X = R(-Abs(Out.Y) * Wide * Half - 20, Abs(Out.Y) * Wide * Half + 20);
	BoxLocation.Y = R(-Abs(Out.X) * Wide * Half - 20, Abs(Out.X) * Wide * Half + 20);
}
function Tint(color C, float K)
{
	ParticleColor.X = R(C.R / 255.0 * K * 0.85, C.R / 255.0 * K); ParticleColor.Y = R(C.G / 255.0 * K * 0.85, C.G / 255.0 * K); ParticleColor.Z = R(C.B / 255.0 * K * 0.85, C.B / 255.0 * K);
}
defaultproperties
{
	bNoDelete=False
	bStatic=False
	ParticleStyle=STY_Translucent
	FadeStyle=STY_Translucent
	bRespawnParticles=True
	bUseRandomTex=True
	bUnlit=True
	RenderPass=RP_Translucent
	VisibilityBox=(Min=(X=-600,Y=-600,Z=-50),Max=(X=600,Y=600,Z=600))
}
