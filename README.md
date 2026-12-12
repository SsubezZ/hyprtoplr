# hyprtoplr

Top Layer visibility plugin for Hyprland. Adds some top layer visibility dispatchers to Hyprland.
[mainly with fullscreen]

https://github.com/user-attachments/assets/5c054224-4a0a-459e-9fb1-fcb9b82fdaf5

## Installation

### Through hyprpm

```
hyprpm add https://github.com/SsubezZ/hyprtoplr
hyprpm enable hyprtoplr
hyprpm reload
```

### Manual

```
git clone https://github.com/SsubezZ/hyprtoplr
cd hyprtoplr
make all

hyprctl plugin load /path/to/hyprtoplr.so # should be absoulute
```

## Functions

All functions are available under `hl.plugin.hyprtoplr`, e.g. `hl.plugin.hyprtoplr.toggle()`.

| Name           | Description                                                                                      | Usage                                |
| -------------- | ------------------------------------------------------------------------------------------------ | ------------------------------------ |
| **show**       | Forces top layers to be visible, regardless of workspace fullscreen state.                       | `hl.plugin.hyprtoplr.show()`          |
| **hide**       | Forces top layers to be hidden, regardless of workspace fullscreen state.                        | `hl.plugin.hyprtoplr.hide()`          |
| **toggle**     | Toggles top layers visibility, but respects fullscreen rules of the active or special workspace. | `hl.plugin.hyprtoplr.toggle()`        |
| **justtoggle** | Toggles top layers visibility unconditionally, ignoring workspace and fullscreen rules.          | `hl.plugin.hyprtoplr.justtoggle()`    |
| **reset**      | Resets the state of the visibilty.                                                               | `hl.plugin.hyprtoplr.reset()`         |

## Usage

Toggle with swaync to avoid awkward empty area on the top

```lua
hl.bind("SUPER + Z", function()
    hl.plugin.hyprtoplr.toggle()
    hl.exec_cmd("swaync-client -t")
end)
```

| Before                                                                                                                                | After                                                                                                                               |
| ------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------- |
| <img width="1920" height="1080" alt="before" src="https://github.com/user-attachments/assets/ac3bd8bb-d2c3-4c41-8f4e-2d3bc2d2ad98" /> | <img width="1920" height="1080" alt="after" src="https://github.com/user-attachments/assets/d41c26e9-2164-40a7-b43d-76ba39a1be7a"/> |
|                                                                                                                                       |

Close swaync and hide the layer

```lua
hl.bind("SUPER + SHIFT + Z", function()
    hl.exec_cmd("swaync-client -cp")
    hl.plugin.hyprtoplr.hide()
end)
```
