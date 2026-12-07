/**
 * Drag-to-scroll utility.
 *
 * When enabled, clicking and holding the left mouse button on a non-interactive
 * element and dragging will scroll the nearest scrollable ancestor, similar to
 * touch scrolling on a mobile device. Releasing the mouse while moving applies
 * inertia so the content keeps scrolling and decelerates naturally.
 *
 * Interactive elements (inputs, buttons, links, Material components, etc.) are
 * excluded: if the mousedown target or any of its ancestors (up to the
 * scrollable container) matches an excluded selector, drag-to-scroll is not
 * activated.
 */

const EXCLUDED_SELECTOR = [
  'input',
  'textarea',
  'select',
  'button',
  'a',
  '[contenteditable]',
  'mat-slider',
  'mat-select',
  '[role="button"]',
  '[role="tab"]',
  '[role="slider"]',
  '[role="checkbox"]',
  '[role="radio"]',
  '[role="switch"]',
  '[role="menuitem"]',
  '[role="option"]',
  '[role="listbox"]',
].join(', ');

/**
 * Scrollable containers (or their overlay ancestors) that allow drag-to-scroll
 * even when the target is an interactive element. This is what lets the user
 * drag to scroll inside select dropdowns, whose options are otherwise
 * excluded interactive elements.
 */
const WHITELIST_SELECTOR = [
  '.mat-mdc-select-panel',
  '.mat-mdc-menu-panel',
  '.mat-mdc-list-panel',
  '.mat-select-panel',
  '.mat-menu-panel',
].join(', ');

/** Pixels of movement required before drag-to-scroll activates. */
const DRAG_THRESHOLD = 20;
/**
 * Time constant (ms) of the exponential velocity decay during momentum.
 * A larger value means the content coasts longer. The total distance travelled
 * is `releaseVelocity * MOMENTUM_TIME_CONSTANT`.
 */
const MOMENTUM_TIME_CONSTANT = 400;
/** Minimum release velocity (px/ms) required to start momentum. */
const MOMENTUM_MIN_VELOCITY = 0.05;
/** Release velocity (px/ms) below which an axis is considered settled. */
const MOMENTUM_STOP_VELOCITY = 0.2;
/** Maximum release velocity (px/ms) to avoid absurd flings. */
const MOMENTUM_MAX_VELOCITY = 3;
/** Maximum momentum duration as a safety cap (ms). */
const MOMENTUM_MAX_DURATION = 4000;
/** Window (ms) of recent movement used to estimate the release velocity. */
const VELOCITY_WINDOW = 100;
/** Ignore a release if the last movement was older than this (ms). */
const VELOCITY_SAMPLE_MAX_AGE = 100;

interface Sample {
  x: number;
  y: number;
  t: number;
}

/**
 * Returns true if drag-to-scroll should be blocked for `target` within the
 * scrollable `boundary`.
 *
 * If the scrollable container is inside a whitelisted overlay (e.g. a select
 * dropdown panel), drag-to-scroll is allowed even over interactive elements
 * (the options), so the list can be scrolled by dragging. Otherwise, the
 * target or any ancestor up to the boundary matching an interactive selector
 * blocks drag-to-scroll.
 */
function isExcluded(target: Element, boundary: Element): boolean {
  // Whitelisted overlay: allow drag-to-scroll over its interactive contents.
  let el: Element | null = boundary;
  while (el) {
    if (el.matches(WHITELIST_SELECTOR)) {
      return false;
    }
    el = el.parentElement;
  }
  // Otherwise, block if the target or any ancestor up to the boundary is
  // interactive.
  el = target;
  while (el && el !== boundary) {
    if (el.matches(EXCLUDED_SELECTOR)) {
      return true;
    }
    el = el.parentElement;
  }
  return false;
}

/**
 * Finds the nearest scrollable ancestor of `el`.
 * An element is scrollable if it has `overflow: auto|scroll` on an axis
 * and its scroll size exceeds its client size on that axis.
 */
function findScrollableAncestor(el: Element): Element | null {
  let current: Element | null = el.parentElement;
  while (current && current !== document.body) {
    const style = getComputedStyle(current);
    const oy = style.overflowY;
    const ox = style.overflowX;
    const scrollableY = (oy === 'auto' || oy === 'scroll') && current.scrollHeight > current.clientHeight;
    const scrollableX = (ox === 'auto' || ox === 'scroll') && current.scrollWidth > current.clientWidth;
    if (scrollableY || scrollableX) {
      return current;
    }
    current = current.parentElement;
  }
  return null;
}

export interface DragScrollHandle {
  destroy: () => void;
}

/**
 * Attaches drag-to-scroll listeners to the document.
 * Returns a handle whose `destroy()` method removes all listeners and
 * cleans up any in-progress drag or momentum.
 */
export function enableDragScroll(): DragScrollHandle {
  let potentialDrag = false;
  let dragging = false;
  let startX = 0;
  let startY = 0;
  let container: Element | null = null;
  let startScrollLeft = 0;
  let startScrollTop = 0;

  // Recent movement samples used to estimate the release velocity.
  let samples: Sample[] = [];

  // Set when a drag just ended, to suppress the click event that the browser
  // fires on the element under the cursor on release.
  let suppressClick = false;

  // Momentum state (closed-form exponential decay).
  let momentumRafId: number | null = null;
  let momentumStart = 0; // performance.now() at release
  let momentumV0x = 0; // release velocity (px/ms)
  let momentumV0y = 0;
  let momentumBaseLeft = 0; // scrollLeft at release
  let momentumBaseTop = 0; // scrollTop at release

  function stopMomentum(): void {
    if (momentumRafId !== null) {
      cancelAnimationFrame(momentumRafId);
      momentumRafId = null;
    }
  }

  /**
   * Closed-form displacement (px) travelled since release for a given elapsed
   * time, for an initial velocity `v0` (px/ms) decaying with time constant
   * `tau` (ms): d(t) = v0 * tau * (1 - exp(-t / tau)).
   */
  function displacement(v0: number, elapsed: number): number {
    return v0 * MOMENTUM_TIME_CONSTANT * (1 - Math.exp(-elapsed / MOMENTUM_TIME_CONSTANT));
  }

  function startMomentum(): void {
    const el = container;
    if (!el) return;

    // Estimate release velocity from the movement over the recent window.
    const now = performance.now();
    if (now - samples[samples.length - 1].t > VELOCITY_SAMPLE_MAX_AGE) {
      return; // user was holding still on release
    }
    const windowStart = now - VELOCITY_WINDOW;
    let first = samples[0];
    for (const s of samples) {
      if (s.t >= windowStart) {
        first = s;
        break;
      }
    }
    const last = samples[samples.length - 1];
    const dt = last.t - first.t;
    if (dt <= 0) return;

    let vx = (last.x - first.x) / dt;
    let vy = (last.y - first.y) / dt;

    // Clamp to a sane range.
    const speed = Math.hypot(vx, vy);
    if (speed < MOMENTUM_MIN_VELOCITY) return;
    if (speed > MOMENTUM_MAX_VELOCITY) {
      const scale = MOMENTUM_MAX_VELOCITY / speed;
      vx *= scale;
      vy *= scale;
    }

    momentumStart = now;
    momentumV0x = vx;
    momentumV0y = vy;
    momentumBaseLeft = el.scrollLeft;
    momentumBaseTop = el.scrollTop;

    const step = (now: number) => {
      momentumRafId = null;
      const elapsed = now - momentumStart;

      // Apply the closed-form displacement per axis.
      el.scrollLeft = momentumBaseLeft - displacement(momentumV0x, elapsed);
      el.scrollTop = momentumBaseTop - displacement(momentumV0y, elapsed);

      // Current velocity per axis (px/ms).
      const decay = Math.exp(-elapsed / MOMENTUM_TIME_CONSTANT);
      const vx = momentumV0x * decay;
      const vy = momentumV0y * decay;

      // An axis is settled when its velocity is negligible or it has hit a
      // scroll boundary in the direction of travel. Axes are evaluated
      // independently so a blocked axis (e.g. no horizontal overflow) never
      // cancels momentum on the other axis.
      const xSettled =
        Math.abs(vx) < MOMENTUM_STOP_VELOCITY ||
        (el.scrollLeft <= 0 && vx >= 0) ||
        (el.scrollLeft >= el.scrollWidth - el.clientWidth && vx <= 0);
      const ySettled =
        Math.abs(vy) < MOMENTUM_STOP_VELOCITY ||
        (el.scrollTop <= 0 && vy >= 0) ||
        (el.scrollTop >= el.scrollHeight - el.clientHeight && vy <= 0);

      const done = xSettled && ySettled;
      const timedOut = elapsed > MOMENTUM_MAX_DURATION;

      if (!done && !timedOut) {
        momentumRafId = requestAnimationFrame(step);
      }
    };
    momentumRafId = requestAnimationFrame(step);
  }

  function onMouseDown(e: MouseEvent): void {
    if (e.button !== 0) return;
    const target = e.target as Element | null;
    if (!target || !(target instanceof Element)) return;

    const scrollable = findScrollableAncestor(target);
    if (!scrollable) return;

    if (isExcluded(target, scrollable)) return;

    stopMomentum();
    suppressClick = false;
    potentialDrag = true;
    dragging = false;
    startX = e.clientX;
    startY = e.clientY;
    samples = [{ x: e.clientX, y: e.clientY, t: performance.now() }];
    container = scrollable;
    startScrollLeft = scrollable.scrollLeft;
    startScrollTop = scrollable.scrollTop;
    // Prevent text selection from starting before the drag threshold is met.
    document.body.style.userSelect = 'none';
  }

  function onMouseMove(e: MouseEvent): void {
    if (!potentialDrag || !container) return;

    const dx = e.clientX - startX;
    const dy = e.clientY - startY;

    if (!dragging) {
      if (Math.abs(dx) < DRAG_THRESHOLD && Math.abs(dy) < DRAG_THRESHOLD) return;
      dragging = true;
      document.body.style.cursor = 'grabbing';
    }

    const now = performance.now();
    samples.push({ x: e.clientX, y: e.clientY, t: now });
    // Drop samples older than the velocity window.
    const cutoff = now - VELOCITY_WINDOW;
    while (samples.length > 2 && samples[0].t < cutoff) {
      samples.shift();
    }

    container.scrollLeft = startScrollLeft - dx;
    container.scrollTop = startScrollTop - dy;
    e.preventDefault();
  }

  function endDrag(): void {
    if (!potentialDrag) return;
    potentialDrag = false;
    const wasDragging = dragging;
    dragging = false;
    document.body.style.userSelect = '';
    document.body.style.cursor = '';

    if (wasDragging) {
      startMomentum();
    }
    container = null;
  }

  function onMouseUp(e: MouseEvent): void {
    if (dragging) {
      // Prevent the default mouseup behavior and flag the upcoming click
      // event for suppression, so releasing over an element (e.g. a dropdown
      // option or a button) does not activate it.
      e.preventDefault();
      suppressClick = true;
    }
    endDrag();
  }

  function onClickCapture(e: MouseEvent): void {
    if (suppressClick) {
      suppressClick = false;
      e.preventDefault();
      e.stopPropagation();
    }
  }

  function onBlur(): void {
    stopMomentum();
    endDrag();
  }

  document.addEventListener('mousedown', onMouseDown);
  document.addEventListener('mousemove', onMouseMove);
  document.addEventListener('mouseup', onMouseUp);
  document.addEventListener('click', onClickCapture, true);
  window.addEventListener('blur', onBlur);

  return {
    destroy(): void {
      document.removeEventListener('mousedown', onMouseDown);
      document.removeEventListener('mousemove', onMouseMove);
      document.removeEventListener('mouseup', onMouseUp);
      document.removeEventListener('click', onClickCapture, true);
      window.removeEventListener('blur', onBlur);
      stopMomentum();
      endDrag();
    },
  };
}
