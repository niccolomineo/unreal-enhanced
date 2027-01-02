// Fog that hangs around a lamp and has its colour, as far as the walls let it
class EnhancedHaze extends EnhancedSpray transient;
function Fill(vector C, float Amount)
{
	local int I; local vector D, At, N; local float Far[6], Big;
	for (I = 0; I < 3; I++) ParticleTextures[I] = Texture(DynamicLoadObject("EnhancedLake.Mist" $ I, class'Texture'));
	for (I = 0; I < 6; I++)
	{
		D = vect(0,0,0); Far[I] = 260; if (I < 2) D.X = I * 2 - 1; else if (I < 4) D.Y = I * 2 - 5; else D.Z = I * 2 - 9;
		if (Trace(At, N, Location + D * 260, Location, false) != None) Far[I] = VSize(At - Location);
	}
	Big = FClamp(FMin(Far[0] + Far[1], FMin(Far[2] + Far[3], Far[4] + Far[5])) / 130, 0.5, 1.5);
	BoxLocation.X = R(-Far[0] * 0.8, Far[1] * 0.8); BoxLocation.Y = R(-Far[2] * 0.8, Far[3] * 0.8); BoxLocation.Z = R(-Far[4] * 0.8, Far[5] * 0.6);
	StartingScale = R(Big * 0.8, Big * 1.3);
	SetMaxParticles(Clamp((Far[0] + Far[1]) * (Far[2] + Far[3]) * (Far[4] + Far[5]) / (600000 * Big * Big), 10, 60));
	ParticleColor.X = R(C.X * Amount * 0.6, C.X * Amount); ParticleColor.Y = R(C.Y * Amount * 0.6, C.Y * Amount); ParticleColor.Z = R(C.Z * Amount * 0.6, C.Z * Amount);
}
defaultproperties
{
	LifetimeRange=(Min=9,Max=16)
	BoxVelocity=(X=(Min=-7,Max=7),Y=(Min=-7,Max=7),Z=(Min=-3,Max=5))
	TimeScale(0)=(DrawScaling=0.9,Time=0)
	TimeScale(1)=(DrawScaling=1.3,Time=1)
	FadeInTime=0.35
	FadeOutTime=0.4
	VisibilityBox=(Min=(X=-350,Y=-350,Z=-350),Max=(X=350,Y=350,Z=350))
}
