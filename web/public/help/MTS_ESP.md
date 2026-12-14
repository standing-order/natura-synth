# Follow an MTS-ESP tuning master

Natura's browser instrument uses an optional local tuning relay. It is a read-only client of the official MTS-ESP native library. It sends tuning data to the browser; pitch conversion, note filtering and retuning happen in Natura's C++ engine. It does not host plugins or render audio.

## Setup

1. Install and run your MTS-ESP master using its manufacturer's instructions. The master and Natura relay must run on the same computer and access the same native MTS-ESP library. Natura does not install or redistribute that library or a master.
2. From the Natura source checkout, build the relay with CMake, Ninja and a C++20 compiler:

   ```sh
   cmake -S . -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
   cmake --build build/native --target natura-mts-esp
   ```

   Node.js 24 runs the local transport. On Windows, run these commands in a compiler-enabled terminal. The executable must be at `build/native/natura-mts-esp.exe`.
3. Copy the origin of your synth address, including HTTPS and excluding its trailing path. In that checkout run:

   ```sh
   node tools/mts-esp/relay.mjs --origin https://YOUR-PREVIEW.vercel.app
   ```

   Local development can use an exact HTTP origin, for example `http://127.0.0.1:5176`. Keep the terminal open. Each launch creates a new temporary pairing key. Keep it private; it authorizes reading tuning data.
4. Open Natura at that exact origin, turn POWER on, choose Tuning and paste the key into **Temporary relay key**. Click **Connect** under MTS-ESP. If the browser asks for local-network access, allow it for this synth origin to reach your relay.

The status distinguishes waiting for a master, following, recording pauses and connection errors. A new preview origin must be paired explicitly. The relay accepts only its configured origin and key, and binds only to `127.0.0.1:32179`. Keys are never saved in projects, browser storage or system-info reports. Ctrl-C stops the relay.

## Playback and saved state

The global master table applies to Natura's computer/panel keyboard, sequencer and arp. MIDI input channels 1–16 use the corresponding master channel tables and note filters. A4 reference and master tune still offset the selected table; leave them at 440 Hz and zero cents to follow the master's absolute frequencies exactly.

The native client samples at 10 Hz; the browser requests updates at most four times per second. Changes use the existing pitch glide and 10 ms bank crossfade. This is live tuning, not sample-accurate tuning automation. Repeated native reads reject changes observed during capture. The official API provides no transaction or revision number; stable paired reads are the available consistency check.

Recording pauses tuning updates. Other short engine transitions retry an update. The last successfully applied tuning survives disconnect, relay failure and master loss. These events never silently reset a playing instrument. Reconnect explicitly after POWER off or reload.

Sounds and projects store all 17 pitch/mapping tables in file schema 3. Loading a saved snapshot works without the relay or master and does not reconnect. Scala files continue to use schema 2; ordinary 12-TET files stay schema 1. Live changes do not flood undo history. While following, the master can replace tuning restored by Undo. Disconnect first to edit/undo a snapshot. Import Scala/KBM or Reset to 12-TET disconnects following.

## Browser and installation limits

Loopback requests depend on browser local-network permissions and policies. A blocked request appears as a connection error. Private preview authentication remains unchanged. Managed browsers may block local access. The relay currently requires a source build; signed installers and audio/plugin applications are outside this Phase 1 helper.

The official client is pinned to ODDSound/MTS-ESP commit `f214739b8832e7f297cb9970d0c0efbf783f1462`. Original 0BSD notices are retained in `third_party/mts-esp/`. Tests use an isolated library without installing or taking control of a real master. Real-master interoperability on the owner's setup remains a separate hands-on check.
