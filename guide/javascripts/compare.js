/* AMFP Enhanced guide: before / after comparison (tools/docs/macros.py, compare()).
 *
 * Without JavaScript the two pictures sit side by side (CSS). With it, the "after" picture is
 * laid over the "before" one and clipped at a divider that follows a range input: drag, click,
 * touch or use the arrow keys. Works with Material's instant navigation (document$) and
 * without it. */
(function () {
  "use strict";

  function setup(fig) {
    if (fig.dataset.ready) return;
    var before = fig.querySelector(".amfp-compare__before");
    var after = fig.querySelector(".amfp-compare__after");
    if (!before || !after) return;
    fig.dataset.ready = "1";

    var stage = document.createElement("div");
    stage.className = "amfp-compare__stage";
    var labelBefore = fig.querySelector(".amfp-compare__label--before");
    var labelAfter = fig.querySelector(".amfp-compare__label--after");
    // The pictures may be wrapped in <p> or links by Markdown: move the images themselves.
    var caption = fig.querySelector("figcaption");
    stage.appendChild(before);
    stage.appendChild(after);
    if (labelBefore) stage.appendChild(labelBefore);
    if (labelAfter) stage.appendChild(labelAfter);

    var divider = document.createElement("span");
    divider.className = "amfp-compare__divider";
    divider.setAttribute("aria-hidden", "true");
    stage.appendChild(divider);

    var range = document.createElement("input");
    range.type = "range";
    range.min = "0";
    range.max = "100";
    range.step = "0.5";
    range.value = "50";
    range.className = "amfp-compare__range";
    range.setAttribute("aria-label", fig.getAttribute("data-slider-label") || "Drag to compare");
    stage.appendChild(range);

    // Clear what Markdown left behind (empty paragraphs), keep the caption last.
    Array.prototype.slice.call(fig.childNodes).forEach(function (n) {
      if (n !== caption) fig.removeChild(n);
    });
    fig.insertBefore(stage, caption || null);
    fig.classList.add("amfp-compare--live");

    function update() {
      stage.style.setProperty("--pos", range.value + "%");
    }
    range.addEventListener("input", update);
    update();
  }

  // Animated pairs (motion effects): restart both pictures at the same moment once both have
  // loaded, so the two halves play in step on either side of the divider.
  function syncAnimation(fig) {
    var imgs = fig.querySelectorAll(".amfp-compare__before, .amfp-compare__after");
    if (imgs.length !== 2 || fig.dataset.synced) return;
    var pending = 0;
    function restart() {
      if (fig.dataset.synced) return;
      fig.dataset.synced = "1";
      var stamp = "restart=" + Date.now();
      for (var i = 0; i < imgs.length; i++) {
        var base = imgs[i].getAttribute("src").split("?")[0];
        imgs[i].setAttribute("src", base + "?" + stamp);
      }
    }
    for (var i = 0; i < imgs.length; i++) {
      if (!imgs[i].complete) {
        pending++;
        imgs[i].addEventListener("load", function () { if (--pending === 0) restart(); }, { once: true });
      }
    }
    if (pending === 0) restart();
  }

  function init() {
    var anim = document.querySelectorAll(".amfp-compare[data-animated]");
    for (var j = 0; j < anim.length; j++) syncAnimation(anim[j]);
    var figs = document.querySelectorAll(".amfp-compare");
    for (var i = 0; i < figs.length; i++) setup(figs[i]);
  }

  if (window.document$ && typeof window.document$.subscribe === "function") {
    window.document$.subscribe(init);
  } else if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", init);
  } else {
    init();
  }
})();
