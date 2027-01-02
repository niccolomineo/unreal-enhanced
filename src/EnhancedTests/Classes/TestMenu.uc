// Opens the New Game window of the menu, chooses what the mod adds there, takes a picture and starts it (?Pick=n: the n-th of the games, from 0)
class TestMenu extends Mutator;
var UMenuNewGameClientWindow W; var int Ticks;
function Tick(float Delta)
{
	local PlayerPawn P; local WindowConsole C; local UWindowFramedWindow F; local int I;
	foreach AllActors(class'PlayerPawn', P) break;
	if (P == None) return;
	Ticks++;
	if (Ticks == 60)
	{
		C = WindowConsole(P.Player.Console); C.bQuickKeyEnable = False; C.LaunchUWindow();
		F = UWindowFramedWindow(C.Root.CreateWindow(class<UWindowWindow>(DynamicLoadObject("UMenu.UMenuNewGameWindow", class'Class')), 100, 100, 300, 300, C.Root, true));
		foreach AllObjects(class'UMenuNewGameClientWindow', W) break;
		for (I = 0; I < W.Campaigns.Size(); I++) Log("TRIAL game " $ I $ ": " $ W.Campaigns[I].StartMap $ " | " $ W.Campaigns[I].ScreenShotName);
		W.GameCombo.SetSelectedIndex(int(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Pick")));
	}
	C = WindowConsole(P.Player.Console);
	if (Ticks > 60 && Ticks < 230 && !C.bUWindowActive) { C.bQuickKeyEnable = False; C.LaunchUWindow(); } // the game closes it again when the level has just begun
	if (Ticks == 200) P.ConsoleCommand("shot");
	if (Ticks == 230) W.OKClicked();
	if (Ticks > 600) P.ConsoleCommand("exit");
}
defaultproperties
{
	bAlwaysTick=True
}
