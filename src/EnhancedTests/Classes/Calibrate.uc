class Calibrate extends Mutator;
var Texture Nothing;
function PostBeginPlay()
{
	local CalMesh M; local int I;
	Super.PostBeginPlay();
	for (I = 0; I < 4; I++)
	{
		M = Spawn(class'CalMesh',,, vect(5800,-7580,-1120) + I * vect(0,0,-42), rot(0,0,0));
		if (I == 1) M.ScaleGlow = 2; if (I == 2) M.ScaleGlow = 4; if (I == 3) M.Sprite = Nothing;
	}
}
