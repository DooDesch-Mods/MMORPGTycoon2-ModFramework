---
title: Windows and apps
---

# Windows and apps

There are several ways to show something. All need the capability `ui`.

| Function | Use it for | Status |
| --- | --- | --- |
| [`ui.window`](../reference/functions/ui-window.md) | Tools and quick overviews. A few lines of code. | Stable |
| [`ui.overlay`](../reference/functions/ui-overlay.md) | Information on the screen without a window. The mouse passes through. | Stable |
| [`ui.notify`](../reference/functions/ui-notify.md) | A short message for a few seconds. | Stable |
| [`ui.native`](../reference/functions/ui-native.md) | Windows that look like the game's own, with images. You set every position. | Experimental |
| [`ui.document`](../reference/functions/ui-document.md) | Lists, columns and long content. The layout arranges itself. | Experimental |

## A simple window

```lua
local enabled, amount = true, 5

mt2.ui.window("My mod", function()
    mt2.ui.text("Hello!")
    enabled = mt2.ui.checkbox("Enabled", enabled)
    amount = mt2.ui.number("Amount", amount, 1, 10)
    if mt2.ui.button("Say hello") then mt2.log.info("Hello") end
end)
```

Create the window once. The function draws its contents on every frame, so keep it short. Buttons cannot call experimental gameplay functions directly, see [Which call goes where](../guides/how-mods-work.md#which-call-goes-where).

## All widgets

| Widget | Function |
| --- | --- |
| Text, heading, line | `ui.text`, `ui.heading`, `ui.separator` |
| Button | `ui.button` |
| Switch, number, text field | `ui.checkbox`, `ui.number`, `ui.input` |
| List to choose from, color | `ui.choice`, `ui.color` |
| Table, progress bar | `ui.table`, `ui.progress` |
| Explanation for the last widget | `ui.tooltip` |
| Next widget on the same line | `ui.same_line` |

The `widgets` example shows them, together with an overlay:

<<< ../../examples/widgets/main.lua{lua}

## An app in the Mods window

`ui.app` gives your mod an **Open** button in the Mods window. Players then need no extra shortcut. With `desktop = true`, the mod also gets an icon on the game desktop.

This is the complete `native-app` example:

<<< ../../examples/native-app/main.lua{lua}

1. Call `ui.app` on every frame, also while your window is closed. `open_requested` is true once after the player clicked **Open**.
2. Call `ui.native` while the window is open, directly in `render` and not inside `ui.window`.
3. `ready` is false while the game switches screens. Try again on the next frame.
4. `clicked` lists the buttons that were pressed since the last call, `values` the changed inputs. Keep the values in your own variables.
5. `open` becomes false when the player closes the window.

Texts and values can change at any time. Positions, sizes and widget IDs change only after a reload.

## Widgets of `ui.native`

| Type | Notes |
| --- | --- |
| `text` | `size` and `tone` (`muted`, `error`) |
| `button` | `style`: `button`, `tab`, `row` or `quiet` |
| `input` | `value`, `max_bytes` up to 1024. `submit = "send"` presses the button with the ID `send` on Enter. |
| `image` | `path` to a PNG in your `assets` folder, 1 MiB and 2048 x 2048 pixels at most |
| `panel` | Background area, `tone`: `subtle` or `preview` |

Every widget needs `id`, `x`, `y`, `width` and `height`. The window is 400 to 1100 wide and 300 to 640 high.

## Lists and columns

`ui.document` takes a tree of widgets and arranges it. `examples/document-app` is a searchable list with a detail view:

<<< ../../examples/document-app/main.lua{lua}

The widget types are `text`, `button`, `input`, `selectable`, `separator`, `space`, `panel` and `columns`. Every ID may appear only once in the document. A document can have 200 widgets, 8 levels and 4 columns.

## Show data from the world

Read the data once a second with `mt2.timer.every`, and only draw it in `render`. `examples/world-dashboard` does that with cash, subscribers and the selected building. [Read the world](world-queries.md) lists what you can show.
