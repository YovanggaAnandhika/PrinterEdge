# Deploy PrintEdge Server ke STB Armbian (ARM64)

## 1. Install Prasyarat di STB Armbian
```bash
sudo apt update && sudo apt install -y usbip usbutils
sudo modprobe usbip-core usbip-host
echo -e "usbip-core\nusbip-host" | sudo tee -a /etc/modules
```

## 2. Jalankan `usbipd` (Bind ke Localhost 127.0.0.1 saja)
```bash
sudo usbipd -D --tcp-port 3240
```

## 3. Install Binary & Service
```bash
sudo mkdir -p /etc/printedge /var/lib/printedge
sudo cp printedge-server /usr/local/bin/printedge-server
sudo cp 99-printedge-usb.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
sudo cp printedge.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now printedge
```
