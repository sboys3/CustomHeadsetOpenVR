import { Component, inject } from '@angular/core';
import { CommonModule } from '@angular/common';
import { FormsModule } from '@angular/forms';
import { MatSliderModule } from '@angular/material/slider';
import { MatSlideToggleModule } from '@angular/material/slide-toggle';
import { DriverSettingService } from '../../services/driver-setting.service';
import { PoseSmoothingConfig, Settings } from '../../services/JsonFileDefines';
import { FieldTipComponent } from '../../utilities/field-tip/field-tip.component';
import { SystemReadyComponent } from '../../utilities/system-ready/system-ready.component';
import { clampSensitivity } from './smoothing-profiles';

@Component({
  selector: 'app-smoothing',
  imports: [
    CommonModule,
    FormsModule,
    MatSliderModule,
    MatSlideToggleModule,
    FieldTipComponent,
    SystemReadyComponent
  ],
  templateUrl: './smoothing.component.html',
  styleUrl: './smoothing.component.scss'
})
export class SmoothingComponent {
  private readonly settingsService = inject(DriverSettingService);

  get root(): Settings | undefined { return this.settingsService.values(); }
  get ps(): PoseSmoothingConfig | undefined { return this.root?.poseSmoothing; }

  setEnabled(enabled: boolean) {
    if (!this.ps) { return; }
    this.ps.enable = enabled;
    this.save();
  }

  setSensitivity(value: number) {
    if (!this.ps) { return; }
    this.ps.sensitivity = clampSensitivity(Number(value));
    this.save();
  }

  private save() {
    if (this.root) this.settingsService.save(this.root);
  }
}