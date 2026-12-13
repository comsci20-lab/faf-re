// Maps from FAF's vault, on the Overview and Player hosting pages (one host) and, for admins, the control service's
// overview (one card per host): what the host downloaded for players' games, how much room it takes
// and its limits (size; days a map no game used stays), the downloads in progress, a map fetched ahead of a game, and
// a map removed by hand. A map a lobby, a queued game or a downloading request uses can't be removed.

import type { HostApi, MapCacheView } from "../api.ts";
import { h } from "../dom.ts";
import { ageSeconds, duration } from "../plane/store.ts";
import { confirmAction, toast } from "../ui.ts";

const REFRESH_MS = 3000;
const GB = 1024 * 1024 * 1024;

function size(bytes: number): string {
  if (bytes >= GB) return `${(bytes / GB).toFixed(1)} GB`;
  return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
}

function ago(time: string): string {
  const seconds = ageSeconds(time);
  return seconds === null ? "–" : `${duration(seconds)} ago`;
}

/**
 * The card for the host `api()` gives (null: not connected); `host` names it in the title. `page` keeps its field ids
 * apart from the same card on another page.
 */
export function mapCacheCard(api: () => HostApi | null, host = "", page = ""): { root: HTMLElement; show(): void; hide(): void } {
  const meta = h("span", { class: "card-meta" });
  const idp = `cache-${page}-${host.replace(/[^a-zA-Z0-9_-]/g, "_")}`;
  const body = h("div", { class: "stack" });
  const root = h(
    "section",
    { class: "card" },
    h("div", { class: "card-head" }, h("h2", {}, host === "" ? "Maps from FAF's vault" : `Maps from FAF's vault on ${host}`), meta),
    h("p", { class: "dim small section-help" }, "A player may ask for a vault map this host doesn't have: the host downloads it, keeps it here for later games, and removes the least recently used when the cache is full or a map wasn't played for the age limit."),
    body,
  );
  let timer: number | null = null;
  let view: MapCacheView | null = null;
  let missing = false;
  let editing = false;

  const maxGb = h("input", { id: `${idp}-max-gb`, type: "number", min: 1, max: 10000, step: 1, inputmode: "numeric" });
  const maxDays = h("input", { id: `${idp}-max-days`, type: "number", min: 0, max: 3650, step: 1, inputmode: "numeric" });
  const saveLimits = h("button", { type: "button", class: "btn primary small" }, "Save limits");
  for (const input of [maxGb, maxDays]) input.addEventListener("input", () => (editing = true));
  saveLimits.addEventListener("click", () => void setLimits());
  const folder = h("input", { id: `${idp}-fetch`, type: "text", style: "max-width: 22rem", placeholder: "e.g. loki.v0002", spellcheck: "false", "aria-label": "Vault map folder" });
  folder.addEventListener("keydown", (event) => {
    if (event.key === "Enter") void fetchMap();
  });
  const fetchButton = h("button", { type: "button", class: "btn small" }, "Download");
  fetchButton.addEventListener("click", () => void fetchMap());
  const limits = h(
    "div",
    { class: "stack" },
    h(
      "div",
      { class: "form-grid" },
      h("div", { class: "field" }, h("label", { for: `${idp}-max-gb` }, "Cache size (GB)"), maxGb, h("span", { class: "dim small" }, "Past it, the least recently used maps go.")),
      h("div", { class: "field" }, h("label", { for: `${idp}-max-days` }, "Remove after (days unused)"), maxDays, h("span", { class: "dim small" }, "0 keeps maps until the room is needed.")),
    ),
    h("div", { class: "cores-row" }, saveLimits),
    h("div", { class: "field" }, h("label", { for: `${idp}-fetch` }, "Download ahead of a game"), h("div", { class: "cores-row" }, folder, fetchButton), h("span", { class: "dim small" }, "A vault map's folder, <name>.v<NNNN>.")),
  );
  const list = h("div", {});

  async function load(): Promise<void> {
    const target = api();
    if (target === null) return;
    try {
      view = await target.mapCache(AbortSignal.timeout(8000));
      missing = false;
    } catch (error) {
      const status = (error as { status?: number }).status;
      missing = status === 404;
      if (!missing) meta.textContent = error instanceof Error ? error.message : String(error);
      view = null;
    }
    render();
  }

  function render(): void {
    if (missing) {
      body.replaceChildren(h("p", { class: "dim" }, "This host has no map cache: start its server-host with --map-cache <folder> to let players ask for vault maps it doesn't have."));
      meta.textContent = "off";
      return;
    }
    if (view === null) return;
    const v = view;
    meta.textContent = `${size(v.used_bytes)} of ${size(v.settings.max_bytes)} · ${v.maps.length} ${v.maps.length === 1 ? "map" : "maps"}`;
    if (!editing) {
      maxGb.value = String(Math.max(1, Math.round(v.settings.max_bytes / GB)));
      maxDays.value = String(v.settings.max_days);
    }
    const rows = [
      ...v.downloads.map((d) =>
        h(
          "tr",
          {},
          h("td", { "data-label": "Map" }, h("strong", {}, d.folder)),
          h("td", { "data-label": "Size" }, d.total > 0 ? `${size(d.done)} of ${size(d.total)} (${Math.floor((100 * d.done) / d.total)} %)` : size(d.done)),
          h("td", { "data-label": "Downloaded" }, "downloading…"),
          h("td", { "data-label": "Last used" }, "–"),
          h("td", {}, ""),
        ),
      ),
      ...v.maps.map((m) => {
        const remove = h("button", { type: "button", class: "btn small danger" }, "Remove…");
        remove.disabled = m.in_use;
        remove.title = m.in_use ? "A lobby, a queued game or a request uses it" : "";
        remove.addEventListener("click", () => void removeMap(m.folder, remove));
        return h(
          "tr",
          {},
          h("td", { "data-label": "Map" }, h("strong", {}, m.folder), m.in_use ? h("span", { class: "dim small" }, " in use") : null),
          h("td", { "data-label": "Size" }, size(m.bytes)),
          h("td", { "data-label": "Downloaded" }, ago(m.downloaded)),
          h("td", { "data-label": "Last used" }, m.in_use ? "now" : ago(m.last_used)),
          h("td", {}, remove),
        );
      }),
    ];
    list.replaceChildren(
      rows.length === 0
        ? h("p", { class: "dim" }, "No maps downloaded yet.")
        : h("div", { class: "table-wrap" }, h("table", { class: "grid-table" }, h("thead", {}, h("tr", {}, ...["Map", "Size", "Downloaded", "Last used", ""].map((text) => h("th", { scope: "col" }, text)))), h("tbody", {}, ...rows))),
    );
    if (body.childElementCount === 0) body.replaceChildren(limits, list);
  }

  async function setLimits(): Promise<void> {
    const target = api();
    const gb = Math.round(Number(maxGb.value));
    const days = Math.round(Number(maxDays.value));
    if (target === null || !Number.isFinite(gb) || gb < 1 || !Number.isFinite(days) || days < 0) {
      toast("warn", "Check the limits", "The cache takes 1 GB or more, and 0 or more days.");
      return;
    }
    saveLimits.disabled = true;
    try {
      view = await target.setMapCache({ max_bytes: gb * GB, max_days: days });
      editing = false;
      toast("ok", "Map cache limits saved", `Up to ${gb} GB; ${days === 0 ? "no age limit" : `maps unused for ${days} days are removed`}.`);
    } catch (error) {
      toast("bad", "The host didn't change them", error instanceof Error ? error.message : String(error));
    }
    saveLimits.disabled = false;
    render();
  }

  async function fetchMap(): Promise<void> {
    const target = api();
    const name = folder.value.trim().toLowerCase();
    if (target === null || name === "") return;
    fetchButton.disabled = true;
    try {
      view = await target.fetchVaultMap(name);
      folder.value = "";
      toast("ok", `Downloading ${name}`, "It shows in the list when it's in.");
    } catch (error) {
      toast("bad", "Not downloaded", error instanceof Error ? error.message : String(error));
    }
    fetchButton.disabled = false;
    render();
  }

  async function removeMap(name: string, button: HTMLButtonElement): Promise<void> {
    const target = api();
    if (target === null || !(await confirmAction(`Remove ${name}?`, "The next game on it downloads it again.", "Remove"))) return;
    button.disabled = true;
    try {
      view = await target.removeCachedMap(name);
      toast("ok", `${name} removed`);
    } catch (error) {
      button.disabled = false;
      toast("bad", "Not removed", error instanceof Error ? error.message : String(error));
    }
    render();
  }

  return {
    root,
    show(): void {
      if (timer !== null) return;
      void load();
      timer = window.setInterval(() => void load(), REFRESH_MS);
    },
    hide(): void {
      if (timer !== null) window.clearInterval(timer);
      timer = null;
    },
  };
}
