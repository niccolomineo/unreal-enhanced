// What burns or smoulders: flames, sparks or smoke. Kind as in EnhancedPlaces
class EnhancedFire extends EnhancedSpray;
var bool bMore;
function Start(int Kind)
{
	local int I; local EnhancedFire F; local float W; local Sound S;
	if (Kind == 2 && !bMore) { F = Spawn(Class,,, Location); F.bMore = true; F.Start(4); F = Spawn(Class,,, Location + vect(0,0,8)); F.bMore = true; F.Start(5); }
	if (Kind == 1 && !bMore) { F = Spawn(Class,,, Location); F.bMore = true; F.Start(4); }
	if (Kind == 1 || Kind == 2) { S = Sound(DynamicLoadObject("AmbAncient.Looping.afire2", class'Sound')); AmbientSound = S; SoundRadius = 10 + Kind * 6; SoundVolume = 30 + Kind * 30; SoundPitch = 64; }
	for (I = 0; I < 3; I++) ParticleTextures[I] = Texture(DynamicLoadObject("EnhancedLake.Mist" $ I, class'Texture'));
	W = 5; if (Kind == 2) W = 12; else if (Kind == 0) W = 3; else if (Kind == 3) W = 10;
	BoxLocation.X = R(-W, W); BoxLocation.Y = BoxLocation.X;
	if (Kind == 1 || Kind == 2) // flames
	{
		SetMaxParticles(40); LifetimeRange = R(0.3, 0.5 + 0.25 * Kind);
		BoxVelocity.X = R(-4, 4); BoxVelocity.Y = BoxVelocity.X; BoxVelocity.Z = R(8 * Kind, 22 * Kind); StartingScale = R(0.02 * Kind + 0.05, 0.04 * Kind + 0.08);
		ParticleColor.X = R(0.75, 1); ParticleColor.Y = R(0.1, 0.2); ParticleColor.Z = R(0.004, 0.015);
		TimeScale[1].DrawScaling = 0.35; FadeInTime = 0.15; FadeOutTime = 0.4;
	}
	else if (Kind == 4) // sparks
	{
		for (I = 0; I < 3; I++) ParticleTextures[I] = Texture(DynamicLoadObject("EnhancedLake.Mote", class'Texture'));
		SetMaxParticles(7); LifetimeRange = R(0.8, 2.2); BoxVelocity.X = R(-14, 14); BoxVelocity.Y = BoxVelocity.X; BoxVelocity.Z = R(25, 60); StartingScale = R(0.02, 0.04);
		ParticleColor.X = R(0.8, 1); ParticleColor.Y = R(0.3, 0.5); ParticleColor.Z = R(0.03, 0.1); TimeScale[1].DrawScaling = 0.5; FadeInTime = 0.02; FadeOutTime = 0.6;
	}
	else // smoke
	{
		SetMaxParticles(26); LifetimeRange = R(4, 7); BoxVelocity.X = R(4, 14); BoxVelocity.Y = R(-5, 5); BoxVelocity.Z = R(22, 38); StartingScale = R(0.1 + W * 0.01, 0.18 + W * 0.015);
		if (Kind == 0) { W = 0.4; SetMaxParticles(40); StartingScale = R(0.2, 0.32); LifetimeRange = R(6, 10); } else W = 0.09;
		ParticleColor.X = R(W * 0.8, W); ParticleColor.Y = R(W * 0.85, W * 1.05); ParticleColor.Z = R(W * 1.05, W * 1.3); TimeScale[1].DrawScaling = 7; FadeInTime = 0.12; FadeOutTime = 0.3;
	}
}
defaultproperties
{
	MaxParticles=60
	TimeScale(0)=(DrawScaling=1,Time=0)
	TimeScale(1)=(DrawScaling=1,Time=1)
	VisibilityRadius=3500
	VisibilityBox=(Min=(X=-120,Y=-120,Z=-20),Max=(X=200,Y=120,Z=320))
}
