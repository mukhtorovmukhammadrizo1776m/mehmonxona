"use strict";

(() => {
  const guests = new Map();
  let hotelModule;

  async function loadHotel() {
    const response = await fetch("./hotel-demo.wasm");
    if (!response.ok) throw new Error("Xonalar yuklanmadi.");
    const { instance } = await WebAssembly.instantiate(await response.arrayBuffer());
    return instance.exports;
  }

  window.hotelDemo = async (path, body = "") => {
    hotelModule ??= loadHotel().catch((error) => {
      hotelModule = undefined;
      throw error;
    });
    const hotel = await hotelModule;
    const [room, ...nameParts] = body.split("\n");
    const number = Number(room);
    if (path === "/api/book" || path === "/api/checkout") {
      const booking = path === "/api/book";
      const guest = nameParts.join("\n").trim();
      if (booking && !guest) throw new Error("Mehmon ismini kiriting!");
      if (!Number.isInteger(number) || number < 101 || number > 108) {
        throw new Error("Bunday xona yo‘q!");
      }
      const code = booking ? hotel.reserve_room(number) : hotel.release_room(number);
      if (code === 1) throw new Error("Bunday xona yo‘q!");
      if (code === 2) throw new Error("Bu xona allaqachon band!");
      if (code === 3) throw new Error("Bu xona allaqachon bo‘sh!");
      if (booking) guests.set(number, guest);
      else guests.delete(number);
    }
    return {
      occupied: hotel.occupied_rooms(),
      revenue: hotel.nightly_revenue(),
      rooms: Array.from({ length: 8 }, (_, index) => {
        const number = 101 + index;
        return { number, rate: hotel.room_rate(number), guest: guests.get(number) ?? "" };
      }),
    };
  };
})();
