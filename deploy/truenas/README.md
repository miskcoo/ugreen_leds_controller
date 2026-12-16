# TrueNAS SCALE: DXP480T Plus steady-white power LED

This deployment uses the native **System > Advanced Settings > Init/Shutdown Scripts** feature. Keep both the static CLI executable and `post-init.sh` on a persistent dataset; do not copy either into the TrueNAS root filesystem. No systemd unit or daemon is installed.

## Build and place the files

Build the static CLI on a compatible x86-64 Linux build host:

```bash
make -C cli clean ugreen_leds_cli
```

Create a directory on a persistent dataset, for example:

```text
/mnt/<POOL>/<DATASET>/ugreen-leds/
```

Copy `cli/ugreen_leds_cli` and `deploy/truenas/post-init.sh` into that directory. Set the executable bit on both files from the NAS shell or through the dataset's file-sharing workflow:

```bash
chmod 755 /mnt/<POOL>/<DATASET>/ugreen-leds/ugreen_leds_cli
chmod 755 /mnt/<POOL>/<DATASET>/ugreen-leds/post-init.sh
```

Replace `<POOL>/<DATASET>` with a dataset you have already created and confirmed is persistent. No pool or dataset is created or modified by this project.

## Protect the Post Init payload

Post Init runs as root. The persistent directory, `ugreen_leds_cli` executable and `post-init.sh` must not be modifiable by unprivileged users. Check both filesystem permissions and dataset ACLs, including permissions granted through SMB or NFS shares; do not place these files in a share where an unprivileged account can replace or edit them. A writable script or executable would amount to root code execution at startup.

## Manual test before enabling the bundled wrapper

Run these commands from the TrueNAS shell, substituting the persistent dataset path. The probe is read-only. Continue to `white` only if it identifies ID `0xa5b5` and firmware `0x06`; then verify the physical power LED is steady white before enabling the bundled wrapper.

On the tested physical DXP480T Plus, the probe identified ID `0xa5b5` and firmware `0x06`, and the white command produced steady white. Warm reboot preserved white; shutdown turned it off; Wake-on-LAN restored blinking. After TrueNAS boot, blinking continued until a separate native Post Init inline Bash command restored white. The repository's binary-based `post-init.sh` wrapper has not been tested at boot.

```bash
sudo modprobe i2c-dev
sudo /mnt/<POOL>/<DATASET>/ugreen-leds/ugreen_leds_cli dxp480t probe
sudo /mnt/<POOL>/<DATASET>/ugreen-leds/ugreen_leds_cli dxp480t white
```

## Configure Post Init

In **System > Advanced Settings > Init/Shutdown Scripts**, add:

- **Description:** `UGREEN DXP480T Plus steady-white power LED`
- **Type:** `Script`
- **Script:** `/mnt/<POOL>/<DATASET>/ugreen-leds/post-init.sh`
- **When:** `Post Init`
- **Timeout:** `30` seconds
- **Enabled:** selected

The [TrueNAS 25.10 documentation](https://www.truenas.com/docs/scale/25.10/scaletutorials/systemsettings/advanced/manageinitshutdownscale/) says Post Init scripts run late in startup, just before TrueNAS services start; scripts must be executable, and a shebang selects their interpreter. Review the path and enable the entry only after the implementation has been independently reviewed. This repository does not configure the UI entry remotely.

## Behaviour and limits

The wrapper loads the existing in-tree `i2c-dev` module only if it was not already available, invokes `ugreen_leds_cli dxp480t white`, and attempts to unload the module it loaded. It never uses `i2cset`, scans the bus, forces I2C access, or installs a kernel module. If another process keeps `i2c-dev` busy, cleanup reports that and does not force-unload it.

The CLI validates the controller ID and firmware `0x06`, then sends the four documented steady-white initialization writes. It sets the front power LED state; it is not a hardware-health monitor and does not read or signal disk, network, power-supply or system faults. Other firmware versions and other colors, modes, brightness, disk LEDs and network LEDs are unsupported by this initial integration.
