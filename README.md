# 💬 Messaging3DS

🎮 **Platform:** Nintendo 3DS / 2DS | 💻 **Language:** C / citro2d | 📦 **Format:** `.cia`

**Messaging3DS** is a lightweight Wi-Fi messaging (IRC) client for the Nintendo 3DS. Chat in real time with other 3DS users or PC/mobile friends using the native Nintendo 3DS touch keyboard!

---

## ✨ Features

* **Real-Time Wi-Fi Chat (IRC):** Connects directly to `irc.libera.chat` (`#messaging3ds` by default) or any custom channel.
* **Native 3DS Touch Keyboard (`Swkbd`):** Tap to write messages, change your nickname, or switch channels effortlessly.
* **Dual-Screen Interface:** Live color-coded message feed on the top screen (`400×240`) and quick touch controls on the bottom screen (`320×240`).
* **Cross-Platform:** Talk with other **Messaging3DS** consoles as well as any PC, web, or mobile IRC client.
* Runs smoothly at **60 FPS** on both Old 3DS/2DS and New 3DS/2DS.

---

## 🎮 Controls

| Input | Action |
| :--- | :--- |
| **CONNECT WI-FI** (Touch) | Connect or reconnect to the IRC server |
| **WRITE MESSAGE** (Touch) | Open the 3DS keyboard to send a message |
| **NICKNAME** (Touch) | Change your display name |
| **CHANNEL** (Touch) | Join a different chat channel (e.g. `#3ds`, `#french`) |
| **Start** | Disconnect and exit to HOME Menu |

---

## 📥 Installation (Nintendo 3DS with Luma3DS)

### Option A: Wireless Install via QR Code (FBI)
1. Ensure your 3DS is connected to Wi-Fi and open **FBI**.
2. Go to **Remote Install** > **Scan QR Code**.
3. Scan the QR code below (or from the **[Releases](../../releases/latest)** page) and confirm installation:

![FBI QR Code](../../releases/download/latest/qr.png)

### Option B: Manual Install via SD Card
1. Go to the **[Releases](../../releases/latest)** page and download **`Messaging3DS.cia`**.
2. Copy **`Messaging3DS.cia`** to your 3DS SD card (e.g. inside the `cias/` folder).
3. Open **FBI** on your 3DS, navigate to `SD` > `cias/`, select **`Messaging3DS.cia`**, and choose **Install and delete CIA**.

---

## 🛠️ Automated Cloud Build
Every commit automatically compiles the `.cia` file, custom chat bubble icon/banner, and QR code using **GitHub Actions**, **devkitARM**, **citro2d**, **bannertool**, and **makerom**.
