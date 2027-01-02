// What flies up where something breaks or comes down hard
class EnhancedDust extends EnhancedSpray;
var float Age; var int Shown;
function Burst(float Size, int Of, float Amount) // Of: 1 = clay, 2 = wood, 3 = stone
{
	local int I; local color C;
	for (I = 0; I < 3; I++) ParticleTextures[I] = Texture(DynamicLoadObject("EnhancedLake.Mist" $ I, class'Texture'));
	BoxLocation.X = R(-Size, Size); BoxLocation.Y = BoxLocation.X; BoxLocation.Z = R(-Size * 0.5, Size * 0.5);
	BoxVelocity.X = R(-Size - 25, Size + 25); BoxVelocity.Y = BoxVelocity.X; BoxVelocity.Z = R(5, 30 + Size * 0.6);
	StartingScale = R(0.15 + Size / 70, 0.25 + Size / 40);
	if (Of == 1) { C.R = 210; C.G = 110; C.B = 50; } else if (Of == 2) { C.R = 170; C.G = 115; C.B = 60; } else { C.R = 170; C.G = 135; C.B = 100; }
	if (Of == 3) Tint(C, 0.33); else Tint(C, 0.5);
	I = Clamp(Amount * (10 + Size * 0.5), 3, 60); SetMaxParticles(I); bDisabled = false;
}
function Tick(float Delta) // enough: it goes when the last has faded. Without bRespawnParticles, or if it is stopped at once, the engine draws nothing at all
{
	Age += Delta;
	if (ActiveCount > 0) Shown++;
	if (Shown > 4) { Kill(); Disable('Tick'); } else if (Age > 1) Destroy(); // nobody looks
}
defaultproperties
{
	MaxParticles=60
	bSpawnInitParticles=False
	ParticlesPerSec=400
	bDisabled=True
	bStasisEmitter=False
	LifetimeRange=(Min=1.2,Max=3)
	TimeScale(0)=(DrawScaling=0.5,Time=0)
	TimeScale(1)=(DrawScaling=2,Time=1)
	VelocityLossRate=(X=1.5,Y=1.5,Z=1)
	FadeInTime=0.05
	FadeOutTime=0.85
}
