# Phone sync protocol, version 3

Service `7a1e0001-5c4b-4d1f-9b6e-2f0c6d3a9e10`. The other IDs differ only in the eighth digit. Numbers are little-endian.

| ID | Name | Use |
|---|---|---|
| `…0002` | Control | Write one command |
| `…0003` | Data | Write `offset (4 bytes)` + up to 500 bytes |
| `…0004` | Status | Notifies `command, result, value (4 bytes)` |
| `…0005` | Info | JSON: board, firmware version, protocol, faces, current face, starred faces (`favorites`, as in command `14`), battery. `{}` until unlocked |

| Command | Data after it | Meaning |
|---|---|---|
| `01` | code (4) | Unlock. Three wrong codes close sync |
| `10` | face number (1) | Choose a face |
| `11` | UTC seconds (4), time zone in minutes (2) | Set the clock |
| `12` | UTC seconds (4), name | Set the launch and clear its details. 0 clears it |
| `13` | text, up to 160 bytes | Launch details: rocket, company, pad, mission, status, one per line. Send after `12`. New in protocol 2 |
| `14` | starred faces (4) | Faces that Up and Down use: bit 0 is face 0. At least one, and only faces the watch has. New in protocol 3 |
| `20` | kind (1), size (4), SHA-256 (32) | Start a file. Kind 1 = picture, 2 = firmware |
| `21` | | Finish: check and save |
| `22` | | Cancel the file |
| `30` | | Close sync |

Results: 0 done, 1 locked, 2 bad data, 3 wrong order, 4 storage, 5 checksum, 6 bad firmware, 7 low battery, 8 wrong code. A failed data write notifies with command `40`.

Protocol 1 (firmware 1.0) has no board or version in Info and no command `13`. Protocol 2 (1.1 and 1.2) has no `favorites` in Info and no command `14`.

**Security:** the code stops strangers from changing your watch, but the Bluetooth link is not encrypted. Someone recording the radio nearby during a sync could read the code and use it until sync closes. Firmware is checked for damage, not signed.
