import { ProbabilityCalculator } from '../analysis/ProbabilityCalculator.js';

const COLORS = {
  gridLine: '#123F2D',
  axisLine: '#194D38',
  targetBar: '#DA6119',
  targetBarHover: '#F28444',
  nonTargetBar: '#2A6B51',
  nonTargetBarHover: '#AA5B28',
  measuredOutline: '#F4C095',
  hoverOutline: '#F4F1EA',
  textPrimary: '#F4F1EA',
  textSecondary: '#A9BEB5',
  textTarget: '#F28444',
};

const MAX_DIRECT_BARS = 64;

/**
 * Interactive HiDPI HTML5 Canvas bar chart with lossless 64-bin grouping for N > 64.
 */
export class ProbabilityChart {
  constructor(canvas, onHoverChange) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.onHoverChange = onHoverChange;

    this.searchSpaceSize = 0;
    this.grouped = false;
    this.bars = [];
    this.hoveredIndex = null;
    this.plotRect = { left: 46, top: 14, width: 0, height: 0 };

    this.bindEvents();
    this.observeResize();
  }

  bindEvents() {
    this.canvas.addEventListener('mousemove', (event) => {
      const rect = this.canvas.getBoundingClientRect();
      const x = event.clientX - rect.left;
      const y = event.clientY - rect.top;
      this.updateHover(x, y);
    });

    this.canvas.addEventListener('mouseleave', () => {
      if (this.hoveredIndex !== null) {
        this.hoveredIndex = null;
        this.notifyHover();
        this.render();
      }
    });
  }

  observeResize() {
    const observer = new ResizeObserver(() => {
      this.render();
    });
    observer.observe(this.canvas);
  }

  syncFromEngine(quantumRegister, searchSpace, lastMeasuredIndex = null) {
    const rawProbs = ProbabilityCalculator.calculateAllProbabilities(quantumRegister);
    const n = rawProbs.length;
    this.searchSpaceSize = n;
    this.bars = [];

    if (n <= MAX_DIRECT_BARS) {
      this.grouped = false;
      for (let i = 0; i < n; i += 1) {
        this.bars.push({
          startIndex: i,
          endIndex: i,
          probability: rawProbs[i],
          containsTarget: searchSpace.isTarget(i),
          containsMeasured: lastMeasuredIndex === i,
        });
      }
    } else {
      this.grouped = true;
      for (let bin = 0; bin < MAX_DIRECT_BARS; bin += 1) {
        const startIdx = Math.floor((bin * n) / MAX_DIRECT_BARS);
        const endExcl = Math.floor(((bin + 1) * n) / MAX_DIRECT_BARS);
        if (startIdx >= endExcl) continue;

        let probSum = 0.0;
        let containsTarget = false;
        let containsMeasured = false;
        for (let idx = startIdx; idx < endExcl; idx += 1) {
          probSum += rawProbs[idx];
          if (searchSpace.isTarget(idx)) containsTarget = true;
          if (lastMeasuredIndex === idx) containsMeasured = true;
        }
        this.bars.push({
          startIndex: startIdx,
          endIndex: endExcl - 1,
          probability: probSum,
          containsTarget,
          containsMeasured,
        });
      }
    }

    if (this.hoveredIndex !== null && this.hoveredIndex >= this.bars.length) {
      this.hoveredIndex = null;
    }
    this.notifyHover();
    this.render();
  }

  updateHover(x, y) {
    const { left, top, width, height } = this.plotRect;
    let nextHover = null;

    if (
      this.bars.length > 0 &&
      width > 0 &&
      x >= left &&
      x <= left + width &&
      y >= top &&
      y <= top + height
    ) {
      const slotW = width / this.bars.length;
      const idx = Math.floor((x - left) / slotW);
      if (idx >= 0 && idx < this.bars.length) {
        nextHover = idx;
      }
    }

    if (nextHover !== this.hoveredIndex) {
      this.hoveredIndex = nextHover;
      this.notifyHover();
      this.render();
    }
  }

  notifyHover() {
    if (!this.onHoverChange) return;
    if (this.hoveredIndex !== null && this.bars[this.hoveredIndex]) {
      this.onHoverChange(this.bars[this.hoveredIndex], this.grouped, this.searchSpaceSize);
    } else {
      this.onHoverChange(null, this.grouped, this.searchSpaceSize);
    }
  }

  render() {
    const rect = this.canvas.getBoundingClientRect();
    const cssWidth = Math.max(100, Math.floor(rect.width));
    const cssHeight = Math.max(120, Math.floor(rect.height));
    const dpr = window.devicePixelRatio || 1;

    if (
      this.canvas.width !== Math.floor(cssWidth * dpr) ||
      this.canvas.height !== Math.floor(cssHeight * dpr)
    ) {
      this.canvas.width = Math.floor(cssWidth * dpr);
      this.canvas.height = Math.floor(cssHeight * dpr);
    }

    const ctx = this.ctx;
    ctx.save();
    ctx.scale(dpr, dpr);
    ctx.clearRect(0, 0, cssWidth, cssHeight);

    const padLeft = 46;
    const padRight = 12;
    const padTop = 18;
    const padBottom = 26;
    const plotW = Math.max(10, cssWidth - padLeft - padRight);
    const plotH = Math.max(10, cssHeight - padTop - padBottom);
    this.plotRect = { left: padLeft, top: padTop, width: plotW, height: plotH };

    ctx.font = '400 11px Inter, "Segoe UI", system-ui, sans-serif';

    // Y-axis gridlines & percentage ticks (0%, 25%, 50%, 75%, 100%)
    for (let step = 0; step <= 4; step += 1) {
      const fraction = step * 0.25;
      const y = Math.round(padTop + plotH * (1 - fraction)) + 0.5;

      ctx.strokeStyle = step === 0 ? COLORS.axisLine : COLORS.gridLine;
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(padLeft, y);
      ctx.lineTo(padLeft + plotW, y);
      ctx.stroke();

      ctx.fillStyle = COLORS.textSecondary;
      ctx.textAlign = 'right';
      ctx.textBaseline = 'middle';
      ctx.fillText(`${step * 25}%`, padLeft - 8, y);
    }

    // Y-axis vertical rule
    ctx.strokeStyle = COLORS.axisLine;
    ctx.beginPath();
    ctx.moveTo(padLeft + 0.5, padTop);
    ctx.lineTo(padLeft + 0.5, padTop + plotH);
    ctx.stroke();

    if (this.bars.length === 0) {
      ctx.restore();
      return;
    }

    const slotW = plotW / this.bars.length;
    const gap = Math.min(8, Math.max(1.5, slotW * 0.16));
    const barW = Math.max(2, slotW - gap);
    const indexStep = this.bars.length <= 16 ? 1 : this.bars.length <= 32 ? 2 : 8;

    for (let i = 0; i < this.bars.length; i += 1) {
      const bar = this.bars[i];
      const clamped = Math.max(0, Math.min(1, bar.probability));
      let barH = clamped * plotH;
      if (bar.probability > 0 && barH < 2) barH = 2;

      const x = padLeft + i * slotW + gap * 0.5;
      const y = padTop + plotH - barH;
      const isHovered = this.hoveredIndex === i;

      if (bar.containsTarget) {
        ctx.fillStyle = isHovered ? COLORS.targetBarHover : COLORS.targetBar;
      } else {
        ctx.fillStyle = isHovered ? COLORS.nonTargetBarHover : COLORS.nonTargetBar;
      }

      ctx.fillRect(x, y, barW, barH);

      if (bar.containsMeasured) {
        ctx.strokeStyle = COLORS.measuredOutline;
        ctx.lineWidth = 2;
        ctx.strokeRect(x - 1, Math.max(padTop, y - 1), barW + 2, barH + 2);
      } else if (isHovered) {
        ctx.strokeStyle = COLORS.hoverOutline;
        ctx.lineWidth = 1.25;
        ctx.strokeRect(x, y, barW, barH);
      }

      // X-axis index labels
      const showIndex =
        i % indexStep === 0 ||
        i === this.bars.length - 1 ||
        (this.bars.length <= 32 && bar.containsTarget);

      if (showIndex) {
        ctx.fillStyle = bar.containsTarget ? COLORS.textTarget : COLORS.textSecondary;
        ctx.textAlign = 'center';
        ctx.textBaseline = 'top';
        ctx.fillText(String(bar.startIndex), x + barW * 0.5, padTop + plotH + 7);
      }

      // Probability labels directly above bars when uncluttered
      if (this.bars.length <= 16 || (this.bars.length <= 32 && bar.containsTarget)) {
        ctx.fillStyle = bar.containsTarget ? COLORS.textTarget : COLORS.textSecondary;
        ctx.textAlign = 'center';
        ctx.textBaseline = 'bottom';
        ctx.fillText(`${(bar.probability * 100).toFixed(1)}%`, x + barW * 0.5, Math.max(padTop - 2, y - 4));
      }
    }

    ctx.restore();
  }
}
