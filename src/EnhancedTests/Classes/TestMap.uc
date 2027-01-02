// Only for our own checks: writes down what is in a level (?Kinds=...)
class TestMap extends Mutator;
function PostBeginPlay() { SetTimer(1, false); }
function Timer()
{
	local Actor A; local PlayerPawn P;
	foreach AllActors(class'Actor', A)
	{
		if (A.LightType != LT_None) Log("TRIAL light " $ A.Name $ " at " $ A.Location $ " type " $ A.LightType $ " effect " $ A.LightEffect $ " bright " $ A.LightBrightness $ " hue " $ A.LightHue $ " sat " $ A.LightSaturation $ " radius " $ A.LightRadius $ " period " $ A.LightPeriod $ " static " $ A.bStatic);
		if (Mover(A) != None) Log("TRIAL mover " $ A.Name $ " at " $ A.Location $ " tag " $ A.Tag $ " state " $ A.InitialState);
		else if (A.Mesh != None) Log("TRIAL mesh " $ A.Name $ " " $ A.Mesh.Name $ " at " $ A.Location $ " static " $ A.bStatic $ " scale " $ A.DrawScale $ " light " $ A.Sprite $ " hidden " $ A.bHidden);
		if (NavigationPoint(A) != None) Log("TRIAL path " $ A.Name $ " at " $ A.Location);
	}
	foreach AllActors(class'PlayerPawn', P) P.ConsoleCommand("exit");
}
