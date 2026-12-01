# Gamepad

The original game accepted a controller, but on Windows several buttons and the right stick did
not work for new profiles, its prompts were for the keyboard, and many menus needed the mouse.
AMFP Enhanced makes the whole game playable from an Xbox-style controller.

## Button prompts

At the bottom right of the screen, a short prompt shows which button to press, and only when
there is something to do: use a door, carry an object, climb a ladder, read a note. With nothing
in reach, nothing is shown. The prompts follow whatever you touched last: move the mouse and
they show keys; press a button and they show the pad.

{{ compare("hud-controls", "At a door. The original shows nothing; Enhanced names the button.") }}

Turn the prompts off under **Options > Enhanced > Show control hints**.

## Layouts

Choose under **Options > Input > Gamepad layout**. A layout only sets the controller buttons;
your keyboard and mouse keys are kept.

| Action | Classic (original) | Modern |
|---|---|---|
| Move / look | Left stick / right stick | Left stick / right stick |
| Interact, grab, use | RB | RT |
| Lean | RT | LT |
| Sprint | LT (hold) | Left stick click (toggle) |
| Throw | LB | RB |
| Jump / crouch | A / B | A / B |
| Lantern | X | X, or D-pad up |
| Journal | Y | Y, or View |
| Rotate a held object | Right stick click | Right stick click |
| Latest hint | D-pad right | D-pad right |
| Last note | D-pad left | D-pad left |
| Show objective | D-pad down | D-pad down |

A profile played with AMFP Enhanced for the first time is moved to *Modern* once; its previous
key settings are kept in a backup file. You can switch back at any time.

## Look settings

Also under **Options > Input**:

Look acceleration
:   Small stick movements aim finely; holding the stick all the way turns faster after a
    moment. Off gives the original response.

Gamepad vertical look speed
:   Up and down speed on its own. The sensitivity slider sets left and right.

Stick dead zone
:   Raise it if the view drifts by itself (a worn stick).

## Menus and the journal

- Every menu can be used with the pad: **A** selects, **B** goes back, **Y** confirms from
  anywhere in the options window, **LB / RB** switch tabs.
- The profile window works with the pad too: **A** select, **Y** create, **X** delete.
- Dialogs show the buttons for the device you used last.
- In the journal, **LB / RB** turn the pages and **B** returns. The hint shortcut (D-pad right)
  opens a quick look; **B** takes you straight back to the game.
- When a controller is connected, pad buttons show from the very first screen.

{{ shot("gamepad-journal", "The journal, with the buttons for the pad.") }}
