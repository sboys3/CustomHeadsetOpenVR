\# Soft Clip – Installation and Configuration



Soft Clip is an optional feature that improves highlight handling by smoothly compressing bright image values.



\## Enable Soft Clip



1\. Open the Windows Run dialog (`Win + R`).

2\. Enter `%APPDATA%\\CustomHeadset\\` and press Enter.

3\. Open `settings.json` with a text editor.

4\. Locate the existing `customShader` section.

5\. Add the following entries inside that section:



```json

"softClipEnabled": true,

"softClipPoint": 0.7,

"softClipStrength": 0.5

```



Make sure to add commas where necessary to keep the JSON syntax valid. Do not remove or overwrite your existing settings.



\## Configuration options



| Option | Default | Description |

|---|---:|---|

| `softClipEnabled` | `false` | Enables or disables Soft Clip |

| `softClipPoint` | `0.8` | Highlight compression threshold |

| `softClipStrength` | `0.5` | Controls the intensity of the effect |



Soft Clip is disabled by default to preserve the driver's original behavior.



Changes to these settings are detected automatically. A driver restart is not required.

