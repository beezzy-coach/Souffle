// Souffle — carte des capteurs.
// Pas de framework : du JavaScript moderne, lisible par tous. Données : GET api/stations.
"use strict";

const REFRESH_MS = 30_000;
const MAP_CENTER = [45.188, 5.735]; // Grenoble
const MAP_ZOOM = 12;

// Couleurs officielles de l'indice ATMO (classes 1 à 6). 0 = pas de mesure.
const ATMO_COLORS = {
  0: "#c4c4c4",
  1: "#50f0e6",
  2: "#50ccaa",
  3: "#f0e641",
  4: "#ff5050",
  5: "#960032",
  6: "#872181",
};

const state = { stations: [], selectedId: null, markers: new Map(), usingMock: false };

const map = L.map("map").setView(MAP_CENTER, MAP_ZOOM);
L.tileLayer("https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png", {
  maxZoom: 18,
  attribution: "&copy; contributeurs OpenStreetMap",
}).addTo(map);

/** Charge les stations depuis la passerelle, ou les données de démo si elle ne répond pas. */
async function loadStations() {
  try {
    const res = await fetch("api/stations", { headers: { Accept: "application/json" } });
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    state.usingMock = false;
    return await res.json();
  } catch (err) {
    console.warn("Passerelle injoignable, données de démonstration :", err.message);
    state.usingMock = true;
    const res = await fetch("mock-data.json");
    return await res.json();
  }
}

function levelOf(station) {
  return station.atmo ? station.atmo.level : 0;
}

function formatNumber(value, unit) {
  if (value === null || value === undefined) return "—";
  return `${value.toLocaleString("fr-FR", { maximumFractionDigits: 1 })} ${unit}`;
}

function formatTime(timestamp) {
  return new Date(timestamp * 1000).toLocaleTimeString("fr-FR", { hour: "2-digit", minute: "2-digit" });
}

function renderMarkers() {
  for (const station of state.stations) {
    const color = ATMO_COLORS[levelOf(station)];
    // TODO: À implémenter par le développeur (SOU-009)
    // Une station sans mesure depuis plus de 15 minutes doit apparaître en gris, avec la mention
    // « hors ligne depuis … » dans la liste et dans la fiche (règle R-09).
    let marker = state.markers.get(station.id);
    if (!marker) {
      marker = L.circleMarker([station.latitude, station.longitude], {
        radius: 11, weight: 2, color: "#ffffff", fillOpacity: 0.9,
      }).addTo(map);
      marker.on("click", () => select(station.id));
      state.markers.set(station.id, marker);
    }
    marker.setStyle({ fillColor: color });
    marker.bindTooltip(`${station.name} — ${station.atmo ? station.atmo.label : "pas de mesure"}`);
  }
}

function renderList() {
  const list = document.getElementById("station-list");
  list.replaceChildren(
    ...state.stations.map((station) => {
      const li = document.createElement("li");
      const button = document.createElement("button");
      button.type = "button";
      button.addEventListener("click", () => select(station.id));

      const dot = document.createElement("span");
      dot.className = "dot";
      dot.style.background = ATMO_COLORS[levelOf(station)];
      const name = document.createElement("span");
      name.className = "station-name";
      name.textContent = station.name;
      const value = document.createElement("span");
      value.className = "station-value";
      value.textContent = station.latest ? formatNumber(station.latest.pm25, "µg/m³") : "—";

      button.append(dot, name, value);
      li.append(button);
      return li;
    }),
  );
}

function renderDetail() {
  const panel = document.getElementById("detail");
  const station = state.stations.find((s) => s.id === state.selectedId);
  if (!station) {
    panel.hidden = true;
    return;
  }
  panel.hidden = false;
  const m = station.latest;
  const level = levelOf(station);
  const textColor = level >= 4 ? "#ffffff" : "#1f2933";
  panel.innerHTML = `
    <h3></h3>
    <span class="badge" style="background:${ATMO_COLORS[level]};color:${textColor}"></span>
    <div class="grid">
      <div class="tile"><span>PM2.5</span><strong>${formatNumber(m?.pm25, "µg/m³")}</strong></div>
      <div class="tile"><span>PM10</span><strong>${formatNumber(m?.pm10, "µg/m³")}</strong></div>
      <div class="tile"><span>Température</span><strong>${formatNumber(m?.temperature, "°C")}</strong></div>
      <div class="tile"><span>Humidité</span><strong>${formatNumber(m?.humidity, "%")}</strong></div>
    </div>
    <p class="updated">${m ? `Mesure de ${formatTime(m.timestamp)} · batterie ${m.battery} %` : "Aucune mesure reçue"}</p>
  `;
  // textContent pour les données venant des capteurs : jamais d'injection HTML.
  panel.querySelector("h3").textContent = station.name;
  panel.querySelector(".badge").textContent = station.atmo ? station.atmo.label : "Pas de mesure";
  // TODO: À implémenter par le développeur (SOU-013) : courbe PM2.5 des 24 dernières heures
}

function select(id) {
  state.selectedId = id;
  const station = state.stations.find((s) => s.id === id);
  if (station) map.panTo([station.latitude, station.longitude]);
  renderDetail();
}

async function refresh() {
  state.stations = await loadStations();
  document.getElementById("mock-notice").hidden = !state.usingMock;
  document.getElementById("updated").textContent =
    `Mis à jour à ${new Date().toLocaleTimeString("fr-FR", { hour: "2-digit", minute: "2-digit" })}`;
  renderMarkers();
  renderList();
  renderDetail();
}

refresh();
setInterval(refresh, REFRESH_MS);
