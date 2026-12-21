import { Component, output } from '@angular/core';
import { PimaxGenericConfig, HeadsetType } from '../../../services/JsonFileDefines';
import { HeadsetSettingsComponent, HeadsetSettingsConfig } from '../headset-settings/headset-settings.component';
import { PimaxLauncherComponent } from '../pimax-launcher/pimax-launcher.component';

@Component({
  selector: 'app-pimax-generic',
  imports: [HeadsetSettingsComponent, PimaxLauncherComponent],
  templateUrl: './pimax-generic.component.html',
  styleUrl: './pimax-generic.component.scss'
})
export class PimaxGenericComponent {
  navigateToGeneralTab = output<void>();
  HeadsetType = HeadsetType;

  headsetConfig: HeadsetSettingsConfig = {
    driverName: [],
    settingField: 'pimaxGeneric',
    enableText: $localize`Enable Unknown Pimax Headset Driver`,
    enableInfo: $localize`When enabled, the Custom Headset driver will run any Pimax headset that does not match one of the other supported models.`,
    resolutionInfo: $localize`The resolution to run the DisplayPort connection at.`,
    resolutionOptions: [
      { name: 'Auto', x: 0, y: 0 },
    ],
    showResolutionSelector: false,
    showDisplayRotation: false,
    showDriverWarning: false,
    ipdInfo: $localize`The inter pupillary distance of the virtual cameras in SteamVR applications. This IPD should be matched with what you set for the headset's physical IPD to get the correct world scale.`,
    defaultMaxFovX: 100,
    defaultMaxFovY: 90
  };
}
