"use strict";

const byId = (id) => document.getElementById(id);
const roomGrid = byId("rooms");
const filters = [...document.querySelectorAll("[data-filter]")];
const dialog = byId("action-dialog");
const roomSelect = byId("room-select");
const guestInput = byId("guest");
const submit = byId("submit-action");
const months = ["yanvar", "fevral", "mart", "aprel", "may", "iyun",
  "iyul", "avgust", "sentabr", "oktabr", "noyabr", "dekabr"];
const money = new Intl.NumberFormat("uz-UZ", { maximumFractionDigits: 0 });

let hotel;
let activeFilter = "all";
let action;
let busy = false;
let toastTimer;

function formatDate() {
  const now = new Date();
  const time = byId("today");
  time.dateTime = now.toISOString();
  time.textContent = [now.getDate(), months[now.getMonth()], now.getFullYear()].join(" ");
}

function formatMoney(amount) {
  return money.formatToParts(amount).map((part) => part.type === "group" ? " " : part.value).join("");
}

function showConnection(connected) {
  const dot = byId("connection-dot");
  dot.classList.toggle("is-online", connected);
  dot.classList.toggle("is-offline", !connected);
  byId("connection").textContent = connected ? "Demo rejimi" : "Demo yuklanmadi";
}

async function api(path, options) {
  return window.hotelDemo(path, options?.body);
}

function renderMetrics() {
  const { rooms, revenue, occupied } = hotel;
  const free = rooms.length - occupied;
  byId("total").textContent = rooms.length;
  byId("available-summary").textContent = free + " ta bo‘sh";
  byId("occupied").textContent = occupied;
  byId("capacity").textContent = "/ " + rooms.length;
  byId("revenue").textContent = formatMoney(revenue);
  byId("new-booking").disabled = free === 0;

  const meter = byId("segments");
  if (meter.children.length !== rooms.length) {
    meter.replaceChildren(...rooms.map(() => document.createElement("span")));
  }
  [...meter.children].forEach((segment, index) => {
    segment.classList.toggle("filled", index < occupied);
  });
}

function renderRooms(animate) {
  if (!hotel) return;

  const shown = hotel.rooms.filter((room) => {
    if (activeFilter === "free") return !room.guest;
    if (activeFilter === "occupied") return Boolean(room.guest);
    return true;
  });
  byId("room-count").textContent = shown.length + " ta xona";
  byId("empty").hidden = shown.length !== 0;
  byId("empty-title").textContent = activeFilter === "free"
    ? "Bo‘sh xonalar yo‘q." : "Band xonalar yo‘q.";

  const template = byId("room-template");
  roomGrid.replaceChildren(...shown.map((room) => {
    const card = template.content.firstElementChild.cloneNode(true);
    const occupied = Boolean(room.guest);
    const vip = room.number === 107 || room.number === 108;
    const luxury = room.rate === 350000;
    card.classList.toggle("occupied", occupied);
    card.classList.toggle("premium", luxury);
    card.classList.toggle("vip", vip);
    card.classList.toggle("enter", animate);
    card.querySelector("h3").textContent = room.number;
    card.querySelector(".room-type").textContent = vip ? "VIP" : luxury ? "Lyuks" : "Standart";
    card.querySelector(".room-status").textContent = occupied ? "Band" : "Bo‘sh";
    card.querySelector(".room-rate strong").textContent = formatMoney(room.rate);

    const guest = card.querySelector(".room-guest");
    if (occupied) {
      guest.hidden = false;
      guest.textContent = "Mehmon: " + room.guest;
    }

    const button = card.querySelector("button");
    const label = occupied ? "Bo‘shatish" : "Band qilish";
    button.textContent = label;
    button.dataset.room = room.number;
    button.setAttribute("aria-label", room.number + "-xonani " + label.toLowerCase());
    button.addEventListener("click", () => openAction(occupied ? "checkout" : "book", room));
    return card;
  }));
}

function filterRooms(filter) {
  activeFilter = filter;
  filters.forEach((button) => {
    button.setAttribute("aria-pressed", String(button.dataset.filter === filter));
  });
  renderRooms(true);
}

async function loadRooms() {
  byId("retry").disabled = true;
  roomGrid.setAttribute("aria-busy", "true");
  try {
    hotel = await api("/api/hotel");
    showConnection(true);
    byId("load-error").hidden = true;
    renderMetrics();
    renderRooms(true);
  } catch {
    showConnection(false);
    byId("room-count").textContent = "Xonalar yuklanmadi";
    byId("load-error").hidden = false;
  } finally {
    byId("retry").disabled = false;
    roomGrid.setAttribute("aria-busy", "false");
  }
}

function openAction(type, room) {
  action = { type, room };
  const booking = type === "book";
  byId("action-form").reset();
  byId("form-error").hidden = true;
  byId("room-field").hidden = Boolean(room);
  byId("guest-field").hidden = !booking;
  guestInput.required = booking;
  byId("dialog-title").textContent = booking
    ? (room ? room.number + "-xonani band qilish" : "Yangi bron")
    : room.number + "-xonani bo‘shatish";
  byId("dialog-description").textContent = booking
    ? (room ? formatMoney(room.rate) + " so‘m / kecha" : "Bo‘sh xona va mehmon ismini kiriting.")
    : room.guest + " uchun bron yakunlanadi.";
  submit.textContent = booking ? "Band qilish" : "Bo‘shatish";

  if (!room) {
    roomSelect.replaceChildren(...hotel.rooms.filter((entry) => !entry.guest).map((entry) => {
      return new Option(entry.number + " · " + formatMoney(entry.rate) + " so‘m / kecha", entry.number);
    }));
  }
  dialog.showModal();
  if (!booking) byId("cancel").focus();
  else if (room) guestInput.focus();
  else roomSelect.focus();
}

function notify(message) {
  const toast = byId("toast");
  clearTimeout(toastTimer);
  toast.textContent = message;
  toast.classList.add("visible");
  toastTimer = setTimeout(() => toast.classList.remove("visible"), 3200);
}

byId("action-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  if (busy) return;

  const { type, room } = action;
  const booking = type === "book";
  const number = room ? room.number : Number(roomSelect.value);
  const guest = guestInput.value.trim();
  const formError = byId("form-error");
  formError.hidden = true;
  if (booking && !guest) {
    formError.textContent = "Mehmon ismini kiriting!";
    formError.hidden = false;
    guestInput.focus();
    return;
  }

  busy = true;
  submit.disabled = true;
  byId("dismiss").disabled = true;
  byId("cancel").disabled = true;
  try {
    hotel = await api("/api/" + type, {
      method: "POST",
      headers: { "Content-Type": "text/plain; charset=utf-8", "X-Hotel-Action": "1" },
      body: booking ? number + "\n" + guest : String(number),
    });
    showConnection(true);
    renderMetrics();
    renderRooms(false);
    dialog.close();
    const focusTarget = roomGrid.querySelector('[data-room="' + number + '"]')
      || filters.find((button) => button.dataset.filter === activeFilter);
    focusTarget.focus({ preventScroll: true });
    notify(number + (booking ? "-xona band qilindi." : "-xona bo‘shatildi."));
  } catch (error) {
    formError.textContent = error instanceof TypeError || error.name === "TimeoutError"
      ? "Demo yuklanmadi. Qayta urinib ko‘ring."
      : error.message;
    formError.hidden = false;
  } finally {
    busy = false;
    submit.disabled = false;
    byId("dismiss").disabled = false;
    byId("cancel").disabled = false;
  }
});

dialog.addEventListener("cancel", (event) => {
  if (busy) event.preventDefault();
});
byId("dismiss").addEventListener("click", () => dialog.close());
byId("cancel").addEventListener("click", () => dialog.close());
byId("new-booking").addEventListener("click", () => openAction("book"));
byId("retry").addEventListener("click", loadRooms);
byId("reset-filter").addEventListener("click", () => {
  filterRooms("all");
  filters[0].focus();
});
filters.forEach((button) => {
  button.addEventListener("click", () => filterRooms(button.dataset.filter));
});

function updateNavigation() {
  const current = location.hash === "#xonalar" ? "#xonalar" : "#boshqaruv";
  document.querySelectorAll(".nav-link").forEach((link) => {
    const selected = link.hash === current;
    link.classList.toggle("is-current", selected);
    if (selected) link.setAttribute("aria-current", "location");
    else link.removeAttribute("aria-current");
  });
}

const music = byId("holiday-music");
const musicToggle = byId("music-toggle");
music.volume = 0.28;

function removeMusicAutostart() {
  document.removeEventListener("click", startMusicOnInteraction);
  document.removeEventListener("keydown", startMusicOnInteraction);
}

function playMusic() {
  music.play().catch(() => {});
}

function startMusicOnInteraction(event) {
  if (!musicToggle.contains(event.target)) playMusic();
}

music.addEventListener("playing", () => {
  removeMusicAutostart();
  musicToggle.setAttribute("aria-pressed", "true");
});
music.addEventListener("pause", () => {
  musicToggle.setAttribute("aria-pressed", "false");
});
musicToggle.addEventListener("click", () => {
  removeMusicAutostart();
  if (music.paused) playMusic();
  else music.pause();
});
document.addEventListener("click", startMusicOnInteraction);
document.addEventListener("keydown", startMusicOnInteraction);
playMusic();

window.addEventListener("hashchange", updateNavigation);
byId("snow-toggle").addEventListener("click", (event) => {
  const button = event.currentTarget;
  const visible = button.getAttribute("aria-pressed") !== "true";
  button.setAttribute("aria-pressed", String(visible));
  byId("snowfall").hidden = !visible;
});

formatDate();
updateNavigation();
loadRooms();
