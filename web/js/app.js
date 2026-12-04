(() => {
  "use strict";
  const K = window.KONFIGURASI;
  const $ = (id) => document.getElementById(id);
  const ZONA = "Asia/Jakarta";

  let logs = [], event = null, tersambung = false, offsetServer = 0, galatDb = "";

  // Jam dihitung dari "timestamp" (epoch detik), ditampilkan dalam WIB.
  const fmtJam = new Intl.DateTimeFormat("en-GB", { timeZone: ZONA, hour: "2-digit", minute: "2-digit", second: "2-digit", hourCycle: "h23" });
  const fmtTgl = new Intl.DateTimeFormat("en-GB", { timeZone: ZONA, day: "2-digit", month: "2-digit", year: "numeric" });
  const jam = (t) => fmtJam.format(new Date(t * 1000));
  const mmdd = (d) => {
    const s = Math.max(0, Math.ceil(d));
    return String(Math.floor(s / 60)).padStart(2, "0") + ":" + String(s % 60).padStart(2, "0");
  };
  const angka = (v, n = 1) => Number.isFinite(Number(v)) ? Number(v).toFixed(n) : "--";
  const sekarang = () => (Date.now() + offsetServer) / 1000;

  function lencana(el, teks, warna) {
    el.textContent = teks;
    el.className = "lencana " + warna;
  }

  // Sesi = satu kali proses perebusan. Sesi baru jika tProses mengecil,
  // sesi sebelumnya sudah FINISHED, atau data terputus lebih dari 5 menit.
  function sesiTerakhir() {
    let awal = 0;
    for (let i = 1; i < logs.length; i++) {
      const a = logs[i - 1], b = logs[i];
      if (b.tProses < a.tProses || a.state === "FINISHED" || b.timestamp - a.timestamp > 300) awal = i;
    }
    return logs.slice(awal);
  }

  function statusDari(d, sebelum) {
    if (!d) return ["Belum ada data", "abu"];
    if (d.state === "FINISHED") return ["Perebusan Selesai", "hijau"];
    if (d.state !== "RUNNING") return [String(d.state), "abu"];
    if (!(d.wDetik > 0)) return ["Pemanasan Awal", "jingga"];
    if (!sebelum || !(sebelum.wDetik > 0)) return ["Titik Didih Tercapai", "merah"];
    return ["Perebusan Berlangsung", "biru"];
  }

  // Data paling baru: log terakhir, atau event_terakhir bila lebih baru.
  function terkini() {
    const log = logs[logs.length - 1];
    if (event && (!log || event.timestamp > log.timestamp)) {
      const sama = log && log.state === event.state;
      return { ...(sama ? log : {}), ...event };
    }
    return log || null;
  }

  function render() {
    const d = terkini();
    const sesi = sesiTerakhir();
    const log = sesi[sesi.length - 1];
    const aktif = d && d.state === "RUNNING";
    const umur = d ? sekarang() - d.timestamp : Infinity;
    const segar = umur <= K.batasEspOfflineDetik;

    lencana($("online"), tersambung ? "Online" : "Offline", tersambung ? "hijau" : "merah");
    lencana($("fb"), tersambung ? "Terhubung" : "Terputus", tersambung ? "hijau" : "merah");
    if (!d) lencana($("esp"), "Belum ada data", "abu");
    else if (!tersambung) lencana($("esp"), "Tidak diketahui", "abu");
    else if (segar) lencana($("esp"), "Terhubung", "hijau");
    else lencana($("esp"), aktif ? "Terputus" : "Tidak aktif", aktif ? "merah" : "abu");

    $("jam").textContent = jam(sekarang()) + " WIB";
    $("pesan").textContent = galatDb;
    $("pesan").hidden = !galatDb;

    // Bersihkan tampilan jika data kosong
    $("suhu").textContent = d ? angka(d.suhu) : "--";
    $("setpoint").textContent = d ? angka(d.setpoint, 0) + " °C" : "--";
    $("servo").textContent = log && Number.isFinite(log.servoPos) ? angka(log.servoPos) + "°" : "--";
    $("terakhir").textContent = d ? fmtTgl.format(new Date(d.timestamp * 1000)) + " " + jam(d.timestamp) : "--";
    $("suhuKet").textContent = !d ? "Menunggu data" : aktif && !segar ? "Data lama, ESP32 tidak mengirim" : "Pembacaan pukul " + jam(d.timestamp) + " WIB";

    const [teks, warna] = statusDari(d, sesi[sesi.length - 2]);
    lencana($("status"), teks, warna);
    $("statusKet").textContent = (event && event.keterangan) || " ";

    // Mulai = timestamp log pertama dikurangi lama proses saat itu
    const p = sesi[0];
    $("mulai").textContent = p ? jam(p.timestamp - (p.tProses || 0)) + " WIB" : "--";

    // Hitung mundur berjalan tiap detik selama ESP32 masih mengirim data
    let sisa = "--:--", ket = "Menunggu data", selesai = "--", label = "Jam Selesai (Estimasi)";
    if (d && d.state === "FINISHED") {
      sisa = "00:00"; ket = "Perebusan selesai";
      selesai = jam(d.timestamp) + " WIB"; label = "Jam Selesai";
    } else if (aktif && log && log.wDetik > 0) {
      sisa = mmdd(segar ? log.sisaDetik - (sekarang() - log.timestamp) : log.sisaDetik);
      ket = segar ? "Hitung mundur berjalan" : "Nilai terakhir yang diterima";
      selesai = jam(log.timestamp + log.sisaDetik) + " WIB";
    } else if (aktif) {
      ket = "Timer mulai setelah suhu mencapai setpoint";
    }
    $("sisa").textContent = sisa;
    $("sisaKet").textContent = ket;
    $("selesai").textContent = selesai;
    $("labelSelesai").textContent = label;
  }

  function renderTabel() {
    const tbody = $("riwayat");
    tbody.replaceChildren();
    const mulai = Math.max(0, logs.length - K.jumlahBarisTabel);
    for (let i = logs.length - 1; i >= mulai; i--) {
      const d = logs[i];
      // abaikan log sebelumnya bila berasal dari sesi lain
      let seb = logs[i - 1];
      if (seb && (d.tProses < seb.tProses || seb.state === "FINISHED")) seb = null;
      const [teks, warna] = statusDari(d, seb);
      const tr = tbody.insertRow();
      for (const isi of [jam(d.timestamp), angka(d.suhu, 2), d.wDetik > 0 || d.state === "FINISHED" ? mmdd(d.sisaDetik) : "--:--"]) {
        tr.insertCell().textContent = isi;
      }
      const s = document.createElement("span");
      lencana(s, teks, warna);
      tr.insertCell().append(s);
    }
    if (!logs.length) tbody.insertRow().insertCell().textContent = "Belum ada data";
    if (!logs.length) tbody.rows[0].cells[0].colSpan = 4;
  }

  function renderGrafik() {
    const wadah = $("grafik");
    const data = sesiTerakhir();
    $("tooltip").hidden = true;
    if (!data.length) { wadah.innerHTML = '<p class="kosong">Belum ada data</p>'; return; }

    const W = Math.max(260, wadah.clientWidth), H = 260, ki = 40, ka = 12, at = 10, bw = 26;
    const t0 = data[0].timestamp, t1 = Math.max(data[data.length - 1].timestamp, t0 + 1);
    const sp = Number(data[data.length - 1].setpoint) || 90;
    const yMax = Math.ceil(Math.max(100, sp, ...data.map((d) => d.suhu)) / 20) * 20;
    const x = (t) => ki + ((t - t0) / (t1 - t0)) * (W - ki - ka);
    const y = (v) => at + (1 - v / yMax) * (H - at - bw);

    let s = `<svg viewBox="0 0 ${W} ${H}" role="img" aria-label="Grafik suhu terhadap waktu">`;
    for (let v = 0; v <= yMax; v += 20) {
      s += `<line x1="${ki}" x2="${W - ka}" y1="${y(v)}" y2="${y(v)}" stroke="#edeff5"/><text x="${ki - 6}" y="${y(v) + 4}" text-anchor="end">${v}°</text>`;
    }
    const n = W < 450 ? 2 : 4;
    for (let i = 0; i <= n; i++) {
      const t = t0 + ((t1 - t0) * i) / n;
      s += `<text x="${x(t)}" y="${H - 8}" text-anchor="${i === 0 ? "start" : i === n ? "end" : "middle"}">${jam(t).slice(0, 5)}</text>`;
    }
    s += `<line x1="${ki}" x2="${W - ka}" y1="${y(sp)}" y2="${y(sp)}" stroke="#e0a15e" stroke-width="1.5" stroke-dasharray="6 4"/>`;
    // area berwarna di bawah garis suhu
    s += `<defs><linearGradient id="isi" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#7c83db" stop-opacity="0.35"/><stop offset="1" stop-color="#7c83db" stop-opacity="0.03"/></linearGradient></defs>`;
    s += `<polygon fill="url(#isi)" points="${x(t0)},${y(0)} ${data.map((d) => x(d.timestamp).toFixed(1) + "," + y(d.suhu).toFixed(1)).join(" ")} ${x(data[data.length - 1].timestamp)},${y(0)}"/>`;
    s += `<polyline fill="none" stroke="#7c83db" stroke-width="2.5" stroke-linejoin="round" points="${data.map((d) => x(d.timestamp).toFixed(1) + "," + y(d.suhu).toFixed(1)).join(" ")}"/>`;
    s += `<circle id="titik" r="4.5" fill="#7c83db" cx="${x(data[data.length - 1].timestamp)}" cy="${y(data[data.length - 1].suhu)}"/></svg>`;
    wadah.innerHTML = s;

    const svg = wadah.firstChild, tip = $("tooltip"), titik = svg.querySelector("#titik");
    svg.onpointermove = (e) => {
      const kotak = svg.getBoundingClientRect();
      const px = ((e.clientX - kotak.left) / kotak.width) * W;
      const d = data.reduce((a, b) => Math.abs(x(b.timestamp) - px) < Math.abs(x(a.timestamp) - px) ? b : a);
      titik.setAttribute("cx", x(d.timestamp));
      titik.setAttribute("cy", y(d.suhu));
      tip.textContent = jam(d.timestamp) + " · " + angka(d.suhu, 2) + " °C";
      tip.hidden = false;
      tip.style.left = Math.min(wadah.offsetLeft + x(d.timestamp) + 8, wadah.offsetLeft + W - tip.offsetWidth) + "px";
      tip.style.top = wadah.offsetTop + y(d.suhu) + 10 + "px";
    };
    svg.onpointerleave = () => { tip.hidden = true; };
  }

  function semua() { render(); renderTabel(); renderGrafik(); }

  // --- Firebase ---
  function baca(kunci) { try { return localStorage.getItem(kunci); } catch { return null; } }

  $("tombolUrl").onclick = () => {
    const url = prompt("Tempel databaseURL Realtime Database (kosongkan untuk kembali ke config.js):", baca("databaseURL") || K.firebase.databaseURL);
    if (url === null) return;
    try {
      if (url.trim()) localStorage.setItem("databaseURL", url.trim().replace(/\/+$/, ""));
      else localStorage.removeItem("databaseURL");
      location.reload();
    } catch { alert("Browser menolak penyimpanan. Ubah databaseURL di config.js."); }
  };

  function gagal(err) {
    galatDb = /permission/i.test(err.message)
      ? "Akses ditolak oleh Firebase. Periksa tab Rules: UID akun ini harus diizinkan membaca /logs dan /event_terakhir."
      : "Gagal membaca database: " + err.message;
    render();
  }

  try {
    firebase.initializeApp({ ...K.firebase, databaseURL: baca("databaseURL") || K.firebase.databaseURL });
    const db = firebase.database();

    db.ref(".info/connected").on("value", (s) => { tersambung = s.val() === true; render(); });
    db.ref(".info/serverTimeOffset").on("value", (s) => { offsetServer = s.val() || 0; render(); });

    // Data hanya dibaca setelah admin login
    const refLogs = db.ref("logs").orderByKey().limitToLast(K.jumlahLogDiambil);
    const refEvent = db.ref("event_terakhir");

    function mulaiBaca() {
    refLogs.on("value", (snap) => {
      const baru = [];
      snap.forEach((anak) => {
        const v = anak.val();
        if (v && Number.isFinite(v.timestamp) && Number.isFinite(v.suhu)) baru.push(v);
      });
      logs = baru;
      galatDb = "";
      semua();
    }, gagal);

    refEvent.on("value", (s) => { event = s.val(); render(); }, gagal);
    }

    if (!K.firebase.apiKey) {
      $("login").hidden = false;
      $("masuk").disabled = true;
      $("loginPesan").textContent = "apiKey belum diisi di config.js.";
    } else {
      const auth = firebase.auth();
      auth.onAuthStateChanged((user) => {
        refLogs.off();
        refEvent.off();
        logs = []; event = null; galatDb = "";
        $("login").hidden = !!user;
        $("keluar").hidden = !user;
        document.querySelector("main").hidden = !user;
        semua();
        if (user) mulaiBaca();
      });
      $("login").onsubmit = (e) => {
        e.preventDefault();
        $("loginPesan").textContent = "";
        $("masuk").disabled = true;
        auth.signInWithEmailAndPassword($("email").value.trim(), $("sandi").value)
          .then(() => { $("sandi").value = ""; })
          .catch((err) => {
            $("loginPesan").textContent = /network/i.test(err.code) ? "Tidak ada koneksi internet."
              : /api-key/i.test(err.code) ? "apiKey di config.js salah."
              : /too-many/i.test(err.code) ? "Terlalu banyak percobaan. Coba lagi nanti."
              : /operation-not-allowed|configuration/i.test(err.code) ? "Login Email/Password belum diaktifkan di Firebase."
              : "Email atau password salah.";
          })
          .finally(() => { $("masuk").disabled = false; });
      };
      $("keluar").onclick = () => auth.signOut();
    }

    setTimeout(() => {
      if (!tersambung && !galatDb) {
        galatDb = "Belum tersambung ke Firebase. Periksa internet dan databaseURL (tombol \"Atur database\" atau config.js).";
        render();
      } 
    }, 10000);
    db.ref(".info/connected").on("value", (s) => {
      if (s.val() === true && galatDb.startsWith("Belum tersambung")) { galatDb = ""; render(); }
    });
  } catch (err) {
    galatDb = typeof firebase === "undefined"
      ? "Library Firebase gagal dimuat. Periksa koneksi internet."
      : "Konfigurasi Firebase salah: " + err.message;
  }

  addEventListener("resize", renderGrafik);
  setInterval(render, 1000);
  render();
})();
