// What the pages of the docs site do in the browser: light or dark, the search box, the lists that filter, Lua
// colours in code, a copy button, diagrams. Written by hand; tools/docs/website.py copies it into the site.
(function () {
  "use strict";

  var root = document.body.dataset.root || "";
  var STATES = document.body.dataset.states ? JSON.parse(document.body.dataset.states) : {};
  var SHOWN = 150;

  function escape(text) {
    return String(text).replace(/[&<>"]/g, function (c) {
      return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c];
    });
  }

  // Text with `code` in it, as HTML.
  function marked(text) {
    return escape(text).replace(/`([^`]+)`/g, "<code>$1</code>");
  }

  function words(text) {
    return text.toLowerCase().split(/\s+/).filter(Boolean);
  }

  function asked(name) {
    return new URLSearchParams(location.search).get(name) || "";
  }

  // --- light or dark -------------------------------------------------------------------------------------------
  var theme = document.querySelector(".theme");
  if (theme) {
    theme.addEventListener("click", function () {
      var now = document.documentElement.dataset.theme;
      if (!now) {
        now = matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light";
      }
      var next = now === "dark" ? "light" : "dark";
      document.documentElement.dataset.theme = next;
      try {
        localStorage.setItem("scfa-docs-theme", next);
      } catch (e) {
        /* a browser that keeps nothing still switches for this page */
      }
    });
  }

  var menu = document.querySelector(".menu");
  if (menu) {
    menu.addEventListener("click", function () {
      document.body.classList.toggle("open");
    });
  }

  // --- the search box ------------------------------------------------------------------------------------------
  var box = document.querySelector(".find input");
  var found = document.querySelector(".found");
  var at = -1;

  function search(text) {
    var wanted = words(text);
    var all = window.SCFA_SEARCH || [];
    if (!wanted.length) {
      return [];
    }
    var hits = [];
    for (var i = 0; i < all.length; i++) {
      var title = all[i].t.toLowerCase();
      var rest = title + " " + all[i].d.toLowerCase() + " " + all[i].k.toLowerCase();
      var every = wanted.every(function (word) {
        return rest.indexOf(word) >= 0;
      });
      if (!every) {
        continue;
      }
      var rank = title === wanted[0] ? 0 : title.indexOf(wanted[0]) === 0 ? 1 : title.indexOf(wanted[0]) >= 0 ? 2 : 3;
      if (all[i].k === "Page" && rank < 3) {
        rank -= 0.5;
      }
      hits.push([rank, title.length, i]);
    }
    hits.sort(function (a, b) {
      return a[0] - b[0] || a[1] - b[1] || a[2] - b[2];
    });
    return hits.slice(0, 14).map(function (hit) {
      return all[hit[2]];
    });
  }

  function show(text) {
    var hits = search(text);
    at = -1;
    if (!text.trim()) {
      found.hidden = true;
      return;
    }
    found.innerHTML = hits.length
      ? hits
          .map(function (hit) {
            return (
              '<a href="' + escape(root + hit.u) + '"><span>' + escape(hit.k) + "</span><b>" + escape(hit.t) +
              "</b>" + (hit.d ? "<small>" + escape(hit.d) + "</small>" : "") + "</a>"
            );
          })
          .join("")
      : "<p>Nothing found.</p>";
    found.hidden = false;
  }

  if (box && found) {
    box.addEventListener("input", function () {
      show(box.value);
    });
    box.addEventListener("focus", function () {
      show(box.value);
    });
    box.addEventListener("keydown", function (event) {
      var links = found.querySelectorAll("a");
      if (event.key === "ArrowDown" || event.key === "ArrowUp") {
        event.preventDefault();
        if (!links.length) {
          return;
        }
        at = (at + (event.key === "ArrowDown" ? 1 : -1) + links.length) % links.length;
        links.forEach(function (link, i) {
          link.classList.toggle("at", i === at);
        });
        links[at].scrollIntoView({ block: "nearest" });
      } else if (event.key === "Enter" && links.length) {
        location.href = links[Math.max(at, 0)].href;
      } else if (event.key === "Escape") {
        found.hidden = true;
        box.blur();
      }
    });
    document.addEventListener("click", function (event) {
      if (!event.target.closest(".find")) {
        found.hidden = true;
      }
    });
    document.addEventListener("keydown", function (event) {
      var typing = /^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName);
      if (event.key === "/" && !typing) {
        event.preventDefault();
        box.focus();
      }
    });
  }

  // --- a list that filters: the Lua functions and the switches -------------------------------------------------
  function list(options) {
    var filter = document.getElementById(options.filter);
    var body = document.querySelector("#" + options.table + " tbody");
    if (!filter || !body || !options.rows) {
      return;
    }
    var input = filter.querySelector("input");
    var shown = filter.querySelector(".shown");
    var more = document.getElementById(options.more);
    var chosen = {};
    var all = false;

    filter.querySelectorAll(".chips").forEach(function (group) {
      var name = group.dataset.group;
      chosen[name] = asked(name);
      group.querySelectorAll("button").forEach(function (button) {
        button.classList.toggle("on", button.dataset[name] === chosen[name]);
        button.addEventListener("click", function () {
          chosen[name] = button.dataset[name];
          group.querySelectorAll("button").forEach(function (other) {
            other.classList.toggle("on", other === button);
          });
          draw();
        });
      });
    });
    input.value = asked("q");

    function draw() {
      var wanted = words(input.value);
      var rows = options.rows.filter(function (row) {
        return options.fits(row, chosen) && wanted.every(function (word) {
          return options.text(row).indexOf(word) >= 0;
        });
      });
      var part = all || wanted.length ? rows : rows.slice(0, SHOWN);
      body.innerHTML = part.map(options.draw).join("");
      shown.textContent = rows.length + " of " + options.rows.length + " shown";
      more.hidden = part.length === rows.length;
      more.textContent = "Show all " + rows.length;
    }

    input.addEventListener("input", draw);
    more.addEventListener("click", function () {
      all = true;
      draw();
    });
    draw();
  }

  list({
    filter: "lua-filter",
    table: "lua-list",
    more: "lua-more",
    rows: window.SCFA_LUA,
    fits: function (row, chosen) {
      if (chosen.state && row.s !== chosen.state) {
        return false;
      }
      return !chosen.from || (chosen.from === "added") === (row.o === 1);
    },
    text: function (row) {
      if (!row.x) {
        row.x = (row.n + " " + row.d + " " + row.a + " " + row.r).toLowerCase();
      }
      return row.x;
    },
    draw: function (row) {
      var name = "<code>" + escape(row.n) + "</code>";
      if (row.h) {
        name = '<a href="' + escape(row.h) + '">' + name + "</a>";
      }
      var call = "(" + escape(row.a) + ")" + (row.r ? " &rarr; " + escape(row.r) : "");
      var chips = "";
      if (row.o) {
        chips += ' <span class="chip added">' + escape(row.v || "Added") + "</span>";
      }
      if (row.c) {
        chips += ' <span class="chip changed">Changed</span>';
      }
      return (
        "<tr" + (row.o ? ' class="added"' : "") + "><td>" + name + '<div class="call">' + call + "</div></td>" +
        '<td><span class="chip state-' + row.s + '">' + STATES[row.s] + "</span></td>" +
        "<td>" + marked(row.d) + chips + "</td></tr>"
      );
    },
  });

  list({
    filter: "switch-filter",
    table: "switch-list",
    more: "switch-more",
    rows: window.SCFA_SWITCHES,
    fits: function (row, chosen) {
      return !chosen.area || row.a === chosen.area;
    },
    text: function (row) {
      if (!row.x) {
        row.x = (row.n.join(" ") + " " + row.t.replace(/<[^>]+>/g, "") + " " + row.g).toLowerCase();
      }
      return row.x;
    },
    draw: function (row) {
      var names = row.n
        .map(function (name) {
          return "<code>" + escape(name) + "</code>";
        })
        .join("<br>");
      var facts = [];
      if (row.d) {
        facts.push("Default: " + row.d);
      }
      if (row.s) {
        facts.push("At start: " + row.s);
      }
      if (row.p) {
        facts.push("Applies: " + row.p);
      }
      return (
        "<tr><td>" + names + '<div class="facts">' + escape(row.k) + " · " + escape(row.a) + "</div></td><td>" +
        row.t + (facts.length ? '<div class="facts">' + facts.join(" · ") + "</div>" : "") + "</td></tr>"
      );
    },
  });

  // --- Lua colours in code -------------------------------------------------------------------------------------
  var LUA = new RegExp(
    [
      "(--\\[\\[[\\s\\S]*?\\]\\]|--[^\\n]*)",
      "(\"(?:[^\"\\\\\\n]|\\\\.)*\"|'(?:[^'\\\\\\n]|\\\\.)*'|\\[\\[[\\s\\S]*?\\]\\])",
      "\\b(and|break|do|else|elseif|end|for|function|if|in|local|not|or|repeat|return|then|until|while|true|false|nil)\\b",
      "\\b(0x[0-9a-fA-F]+|\\d+\\.?\\d*(?:[eE][-+]?\\d+)?)\\b",
      "\\b([A-Za-z_][\\w]*)(?=\\s*\\()",
    ].join("|"),
    "g"
  );

  document.querySelectorAll("pre code.language-lua").forEach(function (code) {
    var text = code.textContent;
    var made = "";
    var last = 0;
    text.replace(LUA, function (all, comment, string, keyword, number, call, offset) {
      made += escape(text.slice(last, offset));
      var kind = comment ? "c" : string ? "s" : keyword ? "k" : number ? "n" : "f";
      made += '<span class="tok-' + kind + '">' + escape(all) + "</span>";
      last = offset + all.length;
      return all;
    });
    code.innerHTML = made + escape(text.slice(last));
  });

  // --- a copy button on each block of code ---------------------------------------------------------------------
  document.querySelectorAll("pre > code").forEach(function (code) {
    if (!navigator.clipboard) {
      return;
    }
    var button = document.createElement("button");
    button.type = "button";
    button.className = "copy";
    button.textContent = "Copy";
    button.addEventListener("click", function () {
      navigator.clipboard.writeText(code.textContent).then(function () {
        button.textContent = "Copied";
        setTimeout(function () {
          button.textContent = "Copy";
        }, 1200);
      });
    });
    code.parentNode.appendChild(button);
  });

  // --- the heading being read, in the list on the side ---------------------------------------------------------
  var marks = Array.prototype.slice.call(document.querySelectorAll(".contents a"));
  if (marks.length && "IntersectionObserver" in window) {
    var byId = {};
    marks.forEach(function (mark) {
      byId[decodeURIComponent(mark.getAttribute("href").slice(1))] = mark;
    });
    var watcher = new IntersectionObserver(
      function (entries) {
        entries.forEach(function (entry) {
          if (entry.isIntersecting && byId[entry.target.id]) {
            marks.forEach(function (mark) {
              mark.classList.toggle("at", mark === byId[entry.target.id]);
            });
          }
        });
      },
      { rootMargin: "-60px 0px -70% 0px" }
    );
    Object.keys(byId).forEach(function (id) {
      var heading = document.getElementById(id);
      if (heading) {
        watcher.observe(heading);
      }
    });
  }

  // --- diagrams: only a page that has one loads the library that draws them ------------------------------------
  if (document.querySelector("pre.mermaid")) {
    var script = document.createElement("script");
    script.src = "<mermaid>"; // website.py writes the address and the digest there
    script.integrity = "<mermaid digest>"; // the browser runs no other bytes
    script.crossOrigin = "anonymous"; // without it a browser cannot compare
    script.onload = function () {
      var dark = getComputedStyle(document.documentElement).colorScheme === "dark";
      window.mermaid.initialize({ startOnLoad: false, theme: dark ? "dark" : "default" });
      window.mermaid.run({ querySelector: "pre.mermaid" });
    };
    document.head.appendChild(script);
  }
})();
