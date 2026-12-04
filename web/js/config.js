// KONFIGURASI FIREBASE
// Salin databaseURL dari: Firebase Console > Realtime Database > tab Data (URL di bagian atas).
// Contoh region Singapura: https://NAMA-default-rtdb.asia-southeast1.firebasedatabase.app
// Contoh region US:        https://NAMA-default-rtdb.firebaseio.com
window.KONFIGURASI = {
  firebase: {
    apiKey: "AIzaSyAEVNtx1-ZxH30BG2FMgbqg3iI5d0jc2Ac",
    databaseURL: "https://smart-boiling-control-44cb9-default-rtdb.asia-southeast1.firebasedatabase.app",
    projectId: "smart-boiling-control-44cb9"
  },
  batasEspOfflineDetik: 45,   // ESP32 dianggap tidak aktif jika tidak ada data selama ini
  jumlahLogDiambil: 600,      // data log terbaru yang dibaca
  jumlahBarisTabel: 15
};
