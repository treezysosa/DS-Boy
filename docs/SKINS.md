# DS BOY color skins

Click the skin name beside **DS BOY** or use **Settings → Color skins**. Select any tile to preview the sampler and the open Note Lab together. The layout, key mapping and signal path stay the same.

![Skin picker with Pink Panther preview](SkinPicker.png)

* **SAVE** keeps the current choice for future instances.
* **CANCEL**, Escape or clicking outside the card returns to the color active before preview.
* **DEFAULT** previews Aqua Boy and clears random startup. Click SAVE to keep the reset.

## Random Color on Startup

Enable **RANDOM COLOR ON STARTUP** and click SAVE. Each newly created instrument chooses one skin. The current instrument keeps its color. Reopening the editor, docking or floating Note Lab, and loading presets do not draw a new color. Turn the setting off to return to your manual choice, then click SAVE.

The last color is excluded from the next draw when the preference file is available. Simultaneous starts in separate processes can still pick the same color. The sampler's **RANDOM** button controls audio variations independently.

## Gallery

![All ten skins rendered by the Windows sampler](Skins.png)

| Skin | Accent colors |
| --- | --- |
| AQUA BOY | Turquoise, aqua and pale mint |
| PURPLE HAZE | Violet, lavender and lilac |
| RED ALERT | Red, crimson and coral |
| MATRIX GREEN | Neon green, emerald and lime |
| BLUE NEON | Electric blue, periwinkle and cyan |
| PINK PANTHER | Hot pink, rose and pale pink |
| SUNSET ORANGE | Orange, coral and amber |
| GOLD EDITION | Gold, brass and champagne |
| ICE WHITE | Icy white, silver and pale blue |
| RGB CHAOS | Green, red and blue |

The dark chassis, typography and spacing remain fixed. Meter clipping stays red. Uncertain notes, transient ticks and BPM range selection stay orange. The Windows package includes a Skins folder with the sampler and Note Lab screenshots at full resolution for each palette.

## Preferences

DS BOY stores the manual choice, random startup setting and last active color in the Windows user application data folder under `DS BOY/Appearance.xml`. The VST3 and standalone app share these defaults. Existing instances retain their own active skin. Appearance settings are independent of DAW projects and .dsboy presets. If SAVE reports an error, check that the user application data folder is writable.
