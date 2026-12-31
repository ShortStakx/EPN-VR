# EPN-VR 1.7 for Echo Point Nova

By **Stak Creations**. Unofficial fan mod, not connected with the makers of the game.

A full-body VR mod with its own physics. UEVR only draws the two eyes underneath; the game has no headset support of its own to use instead. **Early build.** The body, aiming and hooks have run in the real game. Everything new since 0.5 has been tested against the game's real guns, animations and code outside the game, not yet inside it.

## Install
1. Get the latest **UEVR nightly** (github.com/praydog/UEVR-nightly/releases). The old 1.05 release will refuse this plugin.
2. In UEVR, press **Import Config** and choose `Greylock-Win64-Shipping.zip`. It contains a plugin DLL, so UEVR may ask you to confirm. If you already have a profile for this game (including an older EPN-VR), delete or back it up first. By hand: extract the zip into `%APPDATA%\UnrealVRMod\Greylock-Win64-Shipping`.
3. In the game's settings turn **DLSS and ray tracing off** for the first run, and use a windowed mode.
4. Start your headset, start the game, load into the world, then inject with UEVR (OpenXR).
5. Stand up straight and recenter (UEVR menu, or your headset's recenter).

Menu: **Insert** on the keyboard, or hold both sticks in. Settings are under **Script UI > EPN-VR**.

## Controls
Every button below can be changed in the launcher under **Settings > Buttons**, or in Script UI > EPN-VR > Buttons.

| Control | Does |
|---|---|
| Right trigger | Fire. Bullets leave the real barrel. On a loaded gun whose slide is back, it lets the slide go for you. Pumps are yours to work |
| Left grip, nothing near your hand | **Grapple**, aimed with your left hand, for as long as you squeeze (Settings > Movement > Hold to grapple). It holds while either your hand or head faces the anchor. Near something you can hold (a ledge, your gun, your belt) the grip takes hold of that instead |
| Left trigger | Hoverboard, for as long as you hold it. Turn off Settings > Movement > Hold to ride hoverboard to press once for on and once for off |
| On the rope, pull your left hand toward you | **Launch yourself along it.** The further and faster you pull, the harder it throws you |
| Left grip at the front of the gun | Hold it with two hands. The hand stays on until you open it or pull well away |
| Right stick press, **held** | Your pickaxe is in your hand. **Swing it to hit.** Let go and your gun is back as you left it |
| Right stick up / down | Next / previous weapon. **In the air, hold it up or down to flip** |
| Left stick | Move |
| Left stick, press | Grenades and powers. They fly where your left hand points |
| A (right, lower) | Jump |
| B (right, upper) | Drop the magazine, or release the slide once a fresh one is in. **When something in front of you can be used, the game's own prompt stands there and B uses it** |
| X (left, lower) | Slow motion. **Hold it for your inventory and loadout** |
| Y (left, upper) | Next power. **Hold it for the game's menu** |
| Left grip at your belt | Take a magazine, shell or rocket |
| Reach to a hip or over a shoulder, squeeze that grip | Draw the gun kept there, see Holsters. A tick in your hand says you are there |
| Left grip on your right chest | Take a grenade (or any power you throw), then really throw it. Open your hand slowly to put it back |
| Left grip on an enemy | Hold on to them for a moment. A fast push shoves them. The right hand works too when it is empty |
| Lean on the board | Steer it. Crouch to go faster |
| Left grip on a surface or object | Climb, or pick it up |

You still steer the board by looking, the same way the mouse steers it on a monitor. Leaning adds to that. Leaning, crouching and enemy contact change real movement, so as a co-op guest crouching and enemies do nothing, and leaning only moves the stick.

**Flips** turn your whole view, like on a monitor. Forward and back both work. If that makes you ill, turn Flips off in Settings > Movement.

### Valve Index
Bind it like any controller. For single fingers the mod starts a small helper, `EPN-VR Fingers.exe`, that reads them from SteamVR and passes them on. It opens and closes with the game and sends nothing anywhere. Without SteamVR your hands still open and close with the buttons.

## Holsters
Every gun you carry has a place on you. Pistols, SMGs and the sawn-off sit on your hips, long guns over your shoulders. Put your right hand there, feel the tick, squeeze the grip, and that gun is in your hand. The left hand reaches the left shoulder.
- Look down and you see the guns on your hips.
- More guns than places? The rest are on the right stick, as before.
- Settings > Holsters turns them off, hides the models, or changes how close your hand must be.

## Menus
While a menu is open you stand in a small camp on a floating island, high up in the game's own sky, and the menu hangs in front of you.
- **It comes with you.** Look away or step aside and the menu glides back in front of you; while you read it or point at it, it hangs still. The camp itself never turns, so your eyes and your balance agree. Settings > Display > **Menu follow**: Off, Drift or Locked to your view.
- **Point** with either hand, **trigger or A** clicks, hold it to drag, the **stick** scrolls.
- **Tabs above the menu:** menu and inventory. X jumps between them too.
- **The inventory** is the game's own loadout screen, opened by itself. The camera never leaves your body. What you pick is put on when you close it.
- **B** goes back, or closes the inventory. Hold B to close the whole menu.
- It works with a real mouse pointer, so keep the game's window in front on your monitor.
- Turn **VR menus** off in Settings > Display to get UEVR's plain screen back.

Words on the tabs, the arm and the magazine are set in the game's own font, in the colours of its menus. Prompts are the game's own prompt.

## The grapple
The game's hook reticle lies **on the surface your rope will reach**: at its distance, tilted the way the rock or wall is. Nothing in reach, no reticle.

The rope goes tight, you hang on it for a moment, then it takes you. By itself it pulls at about half the flat game's strength. The rest is your arm: **pull the rope toward you and you are thrown along it, at up to 60 m/s on top of what you had.** A good heave is an arm's length, quick. A second pull on the same rope is worth less. Keep squeezing as you arrive at a ledge and you catch it.

## Speed
On a desktop a key is always fully down and a mouse turns you in an instant, so turning costs no speed. A thumb and a head cannot do that. The mod gives it back:
- Your speed follows where you push the stick, in the air and on the board, instead of bleeding away in turns.
- The board reaches top speed in about a second and a half.
- A launch from the rope is not eaten by the air right after it.
- A stick pushed most of the way counts as all the way.

Settings > Movement has one slider for the first three (0 is the plain game). Walking and running speed are the game's own.

## Reloading by hand
1. **B** drops the magazine. You can also pull it out with your left hand.
2. A ghost of the next magazine waits at your **belt**. Reach for it and squeeze the **left grip**.
3. Bring it to the gun. The well lights up, and near it the magazine is pulled straight, but **pushing it in is always your own movement**. The gun has its rounds the moment it clicks.
4. If the gun ran dry, do one of these: pull the **slide** with your left hand and let go, press **B**, or pull the **trigger** once. The next pull fires. The slide and bolt you see move with your hand.

- The gun is held steady while you work on it, so its weight never fights your left hand.
- **Bolt rifles:** the bolt works itself after a shot. It is yours when you reload an empty rifle: lift, pull back, push forward, turn down. It stays where you leave it.
- **Scouts:** the cartridges go in one at a time through the **open bolt**, from above. Lift and pull the bolt back, take a cartridge from your belt, lay it in, push the bolt home.
- **Pump shotguns:** push shells in one at a time, then work the pump.
- **LMGs:** the box comes off like a magazine and the handle on top is pulled back. They are the heaviest guns; use both hands.
- **RPG:** the rocket is the magazine. Take one from your belt, bring its tail to the front of the tube and it slides down by itself. You can be well off to the side.
- **RPG recoil:** hold it with **both hands**. In one hand it throws itself at the sky and shoves you back.
- **Single rounds** are held between thumb and fingers, nose first. Let go of one at the opening and it drops in.
- **Revolver, launchers, sawn-off:** B opens them, or squeeze the breach with your left hand. Load, then shut them with your hand on the barrel, by taking the front grip, with a flick of the wrist, B or the trigger.
- Change guns half way and the gun is still half loaded when you draw it again.
- The clicks and clacks are the game's own reload sounds, played when your hand does the thing.
- Unused rounds are never lost.
- Settings > Reload has a simpler mode (no slide) and the game's own reload.

## How guns feel
- The grip never leaves your hand, however fast you move. A heavy gun is **hard to start and stop turning**: move it steadily and it points where you point, flick it and it needs a moment. A second hand takes most of that away.
- **Its middle is out in front of your fist.** In one hand a long gun hangs a little, and when your hand moves the muzzle comes after it and swings through.
- **One hand costs you.** Rifles, shotguns and machine guns held in one hand climb hard, wander and take their time coming down. Two hands cut that to about a sixth, a stock in the shoulder to a tenth. Pistols are fine in one hand. **One-hand penalty** in Settings > Feel changes it, 0 turns it off.
- **The whole gun is solid.** Barrel, magazine and stock bump into walls and rest on ledges, and push loose things over. A gun shoved aside shoots aside.
- Long guns settle when the stock touches your **shoulder** (Virtual stock). Your shoulders carry the load, sink with heavy guns and take the recoil.
- An empty hand hangs loose and closes when you squeeze.
- **Sniper scopes are real.** Bring the glass to your eye. Zoom and picture size are in Settings > Weapon. The scope draws the world a second time, so a smaller picture is faster.

## Make the body yours
1. Hold both arms **straight out to the sides** and squeeze **both grips**. Stay still while the bar fills.
2. When it asks, hold both arms **straight ahead**, shoulder width apart.
3. Then three quick elbow poses, each held for about a second with **straight wrists**: elbows at your sides with forearms forward, fists together at your chest, hands up beside your head. Do nothing for eight seconds to skip them.

The arms, shoulders and back then match yours, your belt sits where your belt is, and your elbows go where your elbows go.

- **Elbows:** the headset cannot see them, but a wrist only bends so far, so the way your hand points gives them away. The straight-arm pose teaches the mod how the controllers sit in your hands.
- **Your body is solid to your own arms.** Elbows swing out around your ribs instead of going through them.
- **Your back bends the way you do.** Bow and your hips hinge while your feet stay put. Crouch and your knees do it. Look down a sight and only the upper back rolls. A glance to the side turns your neck, not your chest.
- **Turning your hand** turns the forearm and a bit of the upper arm with it. The game's bodies have twist bones, but no skin is attached to them, so before 1.0 all of it was wrung out at the wrist.
- **Reaching:** shoulder and chest go first, an arm only stretches for what is still missing.

Each of these has a switch in Settings > Body.
 Do it again any time. The numbers are in Settings > Body; set them to 0 to undo.

- **Mirror:** Settings > Body > Mirror. It draws the world a second time, so turn it off to play.
- **Shadow:** your whole body casts one, head included.

## No floating screens
- **Inside your left forearm:** the game's own HUD, with your hearts, mana and energy, rounds, gun, power and stars. Turn your palm up and look.
- **Beside the magazine:** tip the gun and look at it to see the rounds left.
- The game's flat HUD hides itself once the one on your arm works, and comes back in menus. It also comes back while you stand near a scanner, so the game's own fight screen is there. That also hides quest markers and hints; turn **Hide flat HUD** off in Settings > Display if you miss them.

## Your senses
All of this is in **Settings > Senses**, and each part can be turned off.

- **Touch.** Every gun has its own crack, shove and slide kicking back, and the second hand feels a softer copy. Drag a hand over a wall and you feel it bump by bump, so it stops exactly when you do. The grapple rope, the board and landings are quiet by default (**Movement haptics**). Long buzzing fades so your hands don't go numb.
- **Breath.** Your chest and shoulders rise and fall, faster when you work hard. Stand still for about ten seconds and the mod tries to pick up your real breathing from tiny headset movement and match it. This will not work for everyone: in the study it is based on, it worked for about 60% of people sitting and 30% standing. If it finds nothing, you get a natural rhythm instead. That stays inside the mod: nothing is saved or sent, except a line in the log on your own PC saying it worked and how many breaths a minute. It never moves your aim or your view.
- **Sound.** Everything you hear is the game's own. The mod adds no sounds of its own.
- **Hits** land on the side they came from.
- **Haptic vest.** With bHaptics Player running, recoil, hits, landings, the grapple and your heartbeat reach a bHaptics vest. The mod only talks to the Player on your own PC.
- **Fingers.** They close one after another and lie flat on what you lean against. Your trigger finger follows the trigger.

## Updates
When the launcher opens, and every ten minutes while it stays open, it looks on epn-vr.netlify.app for a newer version, checks what it downloads, then renews itself and the mod. It sends nothing about you or your PC. Turn it off under Fix > Automatic updates. Fix > Check for updates looks right away.

## Files from your game
The launcher unpacks the guns, the arms and the reload animations from your own copy of the game, and again after a game update. The unpacked files stay in `workshop` in this folder. Don't share them: they belong to the game's makers.

## Testing without a headset
In the launcher, choose Test on this screen. A window shows what the headset would show, and mouse and keyboard move your head, hands and buttons. Press F1 in it for the keys.

## The launcher's picture
The painting and logo are Echo Point Nova's own, read from the copy Steam keeps on your PC. They are not inside this mod. If Steam has none, open the game's page in your Steam library once; until then the launcher shows a drawing of its own.

## If something looks wrong
Send me `%APPDATA%\UnrealVRMod\Greylock-Win64-Shipping\epnvr_log.txt`. It lists every hook, bone and weapon axis it found.

| Problem | Try |
|---|---|
| Black or broken eye | UEVR Rendering Method: Synchronized Sequential, or launch with `-dx11` |
| Gun tilted in the hand | Script UI > Weapon > Gun pitch / yaw / forward |
| Body too far forward or in view | Script UI > Body > Move body back, Eyes in front |
| Body missing or odd | Body mode 1 (game arms on the gun) |
| Gun feels floaty or heavy | Settings > Feel > Weapon weight. 0 locks the gun to your hand |
| A gun's magazine or hand is in the wrong place | Tell me which gun and what it was doing |
| Scope is black or missing | Send me the log. Until then, turn Working scope picture off and give The game's own aim zoom a button |
| The rope fires when you wanted to hold something, or the other way round | Tell me what your hand was next to. The grapple can go on any button in Settings > Buttons |
| Too much speed, or it steers you | Settings > Movement > Keep speed in turns, lower or 0 |
| No HUD on the arm | Send me the log. The normal HUD stays on when the display cannot be drawn |
| Menus: nothing happens when you point | Click once on the game's window on the monitor, so it is in front |
| Board too big or small | Settings > Movement > Hoverboard size |
| Shadow or mirror slows things down | Settings > Performance, turn My whole body casts a shadow off. Keep the mirror off while playing |
| Too much going on | Settings > Senses. Turn Layered vibration off first |
| Low frame rate | Headset to 72 Hz, Effects cut to 2, then Headset resolution to 50 and restart, then send me the log |
| Pushed around when you don't want it | Script UI > Physics, turn off climb/vault/push |
| Crash on inject | Remove `plugins\epnvr.dll`. If plain UEVR also crashes, it is not this mod |

## The physics rules
You weigh 75 kg and your arms have limited strength. Everything follows from that:

- **Hands are solid.** They stop at surfaces and slide along them with friction.
- **What you can't move pushes back on you.** Shove a wall in the air and you fly off it. Press down on a ledge and you vault it. On the ground your feet absorb small pushes.
- **A grip is an anchor.** Touch a surface, squeeze the grip, and your body moves around that hand. Let go mid-pull and you keep the speed.
- **Held things have weight.** Heavy guns are slow to turn, and the grapple rope pulls your arm out.
- **Loose objects** can be picked up with the left hand and thrown. Heavy ones drag.
- **The camera is never faked.** No bob, tilt or shake; it moves only when your body does, or when you ask for a flip.

Every strength is a slider in Script UI > Physics. Climbing and pushing work solo or as co-op host. As a guest the host controls your position, so they switch off.

Not simulated: arms getting pinned or tangled, wrestling enemies body to body, and climbing onto moving things.

## Performance
- The mod itself does very little per frame; the settings page shows its real cost in milliseconds, and the log records it every 30 seconds.
- **Effects cut** is automatic (-1): the mod looks at your graphics card and picks a set. 0 changes nothing, 1 is for cards like an RTX 3050, 2 for cards like a GTX 1650.
- **Headset resolution** is automatic (0): the picture handed to the headset is made no larger than your card can fill. It is chosen when the game starts, so a change needs a restart.
- **Adaptive resolution** follows the card's real working time. It cuts glass and sparks first, then resolution, never under Lowest resolution, and climbs back. A slow processor or a loading screen no longer costs you picture.
- **Upscaling**: 1 rebuilds a smaller picture in the anti-aliasing, 0 stretches it like the flat game does. Try 0 if outlines shimmer. 2 is DLSS, a test for RTX cards. On a 3050 it probably costs more than it saves.
- **Foveated rendering** is a test. The mod measures whether it helps on your card and turns it off again if it does not. The log says which.
- **Culling** drops hidden objects and far shadows, and uses simpler shapes far away.
- Set your headset to 72 or 80 Hz. At 120 Hz a frame that is a little late drops you to 40.
- Every 30 seconds the log says what holds the game back. None of this touches the game's own settings files, and turning the mod off gives the game its values back.
- UEVR's object tracker is left off, because the mod doesn't need it and it slows down every object the game creates.

Remove it by deleting the profile folder. No game files are changed.
