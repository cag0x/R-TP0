// R-TP0's documentation in Read the Docs' layout, on top of Doxygen 1.9.8's tree view (docs/header.html loads it):
// the tree's top groups as captions, a breadcrumb with "Edit on GitHub" above the page, Previous/Next between the
// pages, and the versions flyout with an older-version banner from versions.json at the site's root (docs.yml
// writes it; without it, as under `make docs-host`, the flyout lists only this version).
/* global NAVTREE, $ */
(function () {
  "use strict";
  const repo = "https://github.com/cag0x/R-TP0";
  const captions = ["Guides", "Project", "API reference"];
  const page = location.pathname.split("/").pop() || "index.html";
  // whisper.cpp's API, built beside ours into whisper/ with the same look (docs/whisper.Doxyfile): links lead back up.
  const whisper = () => $("#projectname").text().trim().startsWith("whisper.cpp");

  // The pages in reading order, with the group each is in: the Guides, then Project (NAVTREE: docs/DoxygenLayout.xml
  // and docs/pages/guides.dox).
  function pages() {
    const list = [];
    if (whisper()) return list;
    for (const group of NAVTREE[0][2]) {
      if (!Array.isArray(group[2]) || group[0] === "API reference") continue;
      for (const p of group[2]) list.push({ title: p[0], url: p[1], group: group[0], groupUrl: group[1] });
    }
    return list;
  }

  // Where the page's text lives in the repository: [path, true for a page one edits] or null.
  function source() {
    if (whisper()) return null;  // not ours to edit
    const named = { "index.html": "docs/pages/index.md", "guides.html": "docs/pages/guides.dox",
                    "project.html": "docs/pages/guides.dox", "md_CONTRIBUTING.html": "CONTRIBUTING.md",
                    "md_SECURITY.html": "SECURITY.md" };
    if (named[page]) return [named[page], true];
    if (pages().some((p) => p.url === page)) return ["docs/pages/" + page.replace(/\.html$/, ".md"), true];
    let path = null;
    const from = $("div.contents > ul > li").filter(function () { return /\.(h|cpp)$/.test($(this).text()); });
    if (from.length) path = from.first().text();  // a class: the first of the files it was generated from (its header)
    else if (/_8(h|cpp)(_source)?\.html$/.test(page))  // a file or its source: the folders in the path, then the file
      path = $("#nav-path li.navelem").map(function () { return $(this).text(); }).get().join("/");
    if (!path) return null;
    return [(path.startsWith("rty/") ? "core/src/" : "") + path, false];  // STRIP_FROM_PATH: core/src
  }

  function link(href, text, cls) {
    return $("<a>").attr("href", href).text(text).addClass(cls || "");
  }

  // Above the page: R-TP0 » group » page, and the GitHub link.
  function topBar() {
    const crumbs = $('<div class="rtd-crumbs">').append(link(whisper() ? "../index.html" : "index.html", "R-TP0"));
    const add = (el) => crumbs.append(" » ", el);
    if (whisper()) {
      add($("<span>").text("API reference"));
      add(page === "index.html" ? $("<span>").text("whisper.cpp API") : link("index.html", "whisper.cpp API"));
    }
    const here = pages().find((p) => p.url === page);
    const title = $("div.header div.title").first().text().trim();
    if (here) {
      add(link(here.groupUrl, here.group));
      add($("<span>").text(here.title));
    } else if (page === "guides.html" || page === "project.html") {
      add($("<span>").text(title));
    } else if (page !== "index.html") {
      if (!whisper()) add($("<span>").text("API reference"));
      const path = $("#nav-path li.navelem a");
      path.each(function (i) {
        add(i === path.length - 1 ? $("<span>").text($(this).text()) : link($(this).attr("href"), $(this).text()));
      });
      if (!path.length && title) add($("<span>").text(title));
    }
    const bar = $('<div class="rtd-bar">').append(crumbs);
    const src = source();
    if (src) {
      const [path, edit] = src;
      const href = `${repo}/${edit ? "edit" : "blob"}/dev/${path}`;
      bar.append(link(href, edit ? "Edit on GitHub" : "View source on GitHub", "rtd-edit"));
      $("#rtd-edit-footer").append(" · ", link(href, edit ? "Edit this page on GitHub" : "View source on GitHub"));
    }
    $("#doc-content").prepend(bar);
  }

  // Below a page: « Previous / Next ».
  function prevNext() {
    const list = pages();
    const i = list.findIndex((p) => p.url === page);
    if (i < 0) return;
    const side = (p, label, cls) =>
      p ? link(p.url, "", cls).append($("<small>").text(label), $("<span>").text(p.title)) : $("<span>");
    $("div.contents > div.textblock").first().append(
      $('<div class="rtd-prevnext">').append(side(list[i - 1], "« Previous", "rtd-prev"),
                                             side(list[i + 1], "Next »", "rtd-next")));
  }

  // The tree's top groups as captions, always open; Doxygen builds the tree after the page loads, so it waits for it.
  function captionTree() {
    const tree = document.getElementById("nav-tree-contents");
    if (!tree) return;
    const apply = () => {
      $("#nav-tree-contents > ul > li > ul > li").each(function () {
        const item = $(this).children("div.item");
        const label = item.find("a").last().text().trim();
        if (!captions.includes(label) || $(this).hasClass("rtd-caption")) return;
        $(this).addClass("rtd-caption");
        const arrow = item.find("span.arrow");
        if (arrow.length && !$(this).children("ul").is(":visible")) arrow.parent()[0].click();
      });
      // The current page shows its sections under it (once: the reader may close them again).
      const current = $("#nav-tree div.item.selected").first().parent("li");
      if (current.length && !current.hasClass("rtd-opened") && !current.hasClass("rtd-caption")) {
        current.addClass("rtd-opened");
        const arrow = current.children("div.item").find("span.arrow");
        if (arrow.length && !current.children("ul").is(":visible")) arrow.parent()[0].click();
      }
    };
    new MutationObserver(apply).observe(tree, { childList: true, subtree: true });
    apply();
  }

  // The versions flyout at the bottom of the sidebar, and the banner on an older version's pages.
  function versions() {
    const m = location.pathname.match(/^(.*\/)v(\d+\.\d+\.\d+)\/docs\//);
    // whisper.cpp's pages have no R-TP0 version of their own: the site's path has it.
    const current = whisper() ? (m ? m[2] : "") : $("#projectnumber").text().trim();
    const list = $('<div class="rtd-flyout-list" hidden>');
    const bar = $('<button type="button" class="rtd-flyout-bar" aria-expanded="false">')
      .append($("<span>").text(current ? "R-TP0 v: " + current : "R-TP0"), $("<span>").text("▾"));
    bar.on("click", () => {
      list.prop("hidden", !list.prop("hidden"));
      bar.attr("aria-expanded", String(!list.prop("hidden")));
    });
    const github = $("<dl>").append($("<dt>").text("On GitHub"));
    for (const [href, text] of [[repo, "Source"], [repo + "/releases", "Releases"],
                                [repo + "/issues", "Report a problem"]])
      github.append($("<dd>").append(link(href, text)));
    const vers = $("<dl>").append($("<dt>").text("Versions"));
    if (current) vers.append($("<dd>").append($("<b>").text(current)));
    list.append(vers, github);
    $("#side-nav").append($('<div class="rtd-flyout">').append(list, bar));
    if (!m) return;  // not on the site (make docs-host): only this version
    fetch(m[1] + "versions.json").then((r) => (r.ok ? r.json() : null)).then((json) => {
      if (!json || !Array.isArray(json.versions) || !json.versions.length) return;
      vers.find("dd").remove();
      for (const v of json.versions)
        vers.append($("<dd>").append(v === current ? $("<b>").text(v) : link(`${m[1]}v${v}/docs/index.html`, v)));
      const newest = json.versions[0];
      if (newest !== current && json.versions.includes(current))
        $(".rtd-bar").after($('<div class="rtd-banner">').append(
          "You're reading the docs of ", $("<b>").text(current), ". The newest release is ",
          link(`${m[1]}v${newest}/docs/index.html`, newest + " →"), "."));
    }).catch(() => {});
  }

  $(function () {
    if (typeof NAVTREE === "undefined") return;
    topBar();
    prevNext();
    captionTree();
    versions();
  });

  // The light/dark switch as a button with a name, for the keyboard and screen readers (doxygen-awesome gives it only
  // a title and a click handler); doxygen-awesome adds it late, so this waits for it.
  const labelToggle = new MutationObserver(() => {
    const toggle = document.querySelector("doxygen-awesome-dark-mode-toggle");
    if (!toggle) return;
    labelToggle.disconnect();
    $(toggle).attr({ role: "button", tabindex: "0", "aria-label": "Light or dark" }).on("keydown", function (e) {
      if (e.key !== "Enter" && e.key !== " ") return;
      e.preventDefault();
      this.click();
    });
  });
  labelToggle.observe(document.documentElement, { childList: true, subtree: true });
})();
