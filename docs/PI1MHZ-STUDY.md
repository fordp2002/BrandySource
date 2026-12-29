# Study: a Pi1MHz as the Master's ADFS hard disc

*Machine-generated document: written by Claude Opus 5.6 (claude-opus-5-6), 29 December 2026.*

**The aim:** Panos on a real Master from a hard disc instead of a floppy, set up and filled from the PC.

**Can it be set up remotely? Yes, all but the first few minutes.** Someone has to fit it, and give it the WiFi password once. After that discs can be made, sent, changed and backed up from the PC, with the Master left on.

This comes from the [Pi1MHz's own documents and source](https://github.com/dp111/Pi1MHz) (15 December 2026, release V1.41). **Nothing here has been tried on our Master yet.** The disc has been tried in Beebium: Panos starts from it, and its small test programs pass.

## 1. Why

Panos looks on the disc for every command that is not built in. On the Master's floppy (a Gotek) that takes about 22 seconds. In Beebium it is about 20 seconds from a floppy, and under 3 from a hard disc. The Pi1MHz should be nearer to the last, but that has to be measured.

## 2. What it is

A Raspberry Pi on a small board that plugs into the 1MHz bus. To ADFS it is Acorn's SCSI hard disc. The Master needs no new ROM. Each disc is a file on the Pi's SD card:

| File on the card | What it is |
| --- | --- |
| `/BeebSCSI0/scsi0.dat` | ADFS drive 0 |
| `/BeebSCSI0/scsi1.dat` to `scsi7.dat` | Drives 1 to 7 |
| `/BeebSCSI1/`, `/BeebSCSI2/` and so on | More sets of discs, of which one is in use |
| `/Pi1MHz/Pi1MHz.cfg` | The settings, with the WiFi's among them |

**Our disc images should fit as they are.** `make panos` makes `brandy.dat` with 306 cylinders, 4 heads and 33 sectors, which is the Pi1MHz's own default.

## 3. What can be done from where

| Step | By hand | From the PC |
| --- | --- | --- |
| Plug the board in, with the Master **off** | Yes | |
| Put the firmware on the SD card | Once | Later versions can be sent over WiFi |
| Give it the WiFi name and password | Once | |
| Tell the Master to start with a hard disc | | Yes, by the One ROM |
| Make a disc and send it | | Yes, over WiFi |
| Change to another set of discs | | Yes, by the One ROM |
| Start Panos and test | | Yes, by the One ROM |
| Back up a disc | | Yes, over WiFi |
| Restart the Pi | | Yes, from its web page |
| Switch the Master off and on | Yes | |

**Use a Pi Zero 2 W if there is one.** It has WiFi, needs less power than a 3B+, and its USB socket is there in case the WiFi is not.

| Pi | How to reach its card |
| --- | --- |
| Zero 2 W: **the first choice** | WiFi, or a USB lead to the PC (set `usb_mode=device`) |
| Zero W: the second | The same, but slower |
| 3B+ | WiFi or a network cable. USB does not work for this, and it needs the most power |
| Zero without W | USB lead only |

**Without either, the One ROM is enough**, but slow. It copies files to whatever disc ADFS is using, which would be the hard disc. It took over 100 seconds to copy and check Panos's 141 KB to the Gotek.

## 4. Setting it up

It has a micro SD card of its own, so none of your discs are on it. What goes on that is ready on the PC, in `working/pi1mhz-card/card`: release V1.41, and a hard disc with Panos and our tests. The programs are built with `CPU=ns32016soft`, as the FPGA's 32016 has no floating point unit.

### By hand, once

1. **Put the micro SD card in the PC.** It must be FAT32. Cards over 32 GB come as exFAT, and have to be formatted again. Copy everything that is in the `card` folder to it, and not the folder itself.
2. **Add the WiFi at the end of `/Pi1MHz/Pi1MHz.cfg` on the card.** The network must be 2.4 GHz with WPA2, and a password cannot have a `#` in it:

		wifi_ssid=YourNetwork
		wifi_password=YourPassword
		webdav_user=choose-a-name
		webdav_password=choose-another-password

	The last two are for the Pi's web page. Without them anyone on your network can change the card.
3. **Check the power lead with a meter before the Pi is on it.** The Master's drive connector has 12 V as well as 5 V, and 12 V would destroy the Pi. If the Gotek uses that connector too, both need a lead from it.
4. **Switch the Master off** and plug the board into the 1MHz bus. Check which way round it goes in the board's own instructions.
5. **Switch on, wait 30 seconds and press Ctrl-Break.** The Pi can take longer to start than the Master.

### Then from the PC

1. **Is it there?** `http://pi1mhz.local/` should answer. At BASIC's prompt, `X%=0 : CALL &FC88` shows its version and commands.
2. **Set the Master for a hard disc:** `*CONFIGURE HARD`, then Ctrl-Break. The floppy is then drive 4.
3. **Look at the disc**, a line at a time:

		*ADFS
		*CAT

4. **Start the 32016 and Panos**, as on the floppy.

## 5. Using it every day

To put a new build on the Master:

1. `*BYE`, which lets go of the disc. The Pi refuses to replace one that is in use.
2. Send the new one. 10 MB should take some seconds: their guide says about 2 MB a second.

		curl --digest -u NAME -T scsi0.dat http://pi1mhz.local/BeebSCSI0/scsi0.dat

3. `*MOUNT 0`

**This replaces the whole disc**, with anything that was saved on it. Fetch it first if you want to keep that. Or keep several: `*FX147,65,1` and then `*MOUNT 0` change to the discs in `/BeebSCSI1`, until the Pi restarts.

## 6. What could go wrong

| Risk | What to do |
| --- | --- |
| **12 V on the Pi** | Measure the lead first, as above |
| **Too little power** for the Pi and the Gotek together | A Zero 2 W and not a 3B+. If either misbehaves, give the Pi its own 5 V supply |
| **Our 32016 code for hard discs has never run on the FPGA.** ADFS sends those in blocks of 256 bytes, by another way than a floppy. The one-byte version of it was written today, and only the floppy's half has been tested | First run `s6file`, which writes a file, reads it back and compares |
| **The hard disc isn't found** | Press Ctrl-Break again |
| **ADFS stops for ever** if the Pi restarts or loses its card while in use | `*BYE` first. If it happens, a reset by the One ROM |
| **ADFS can hang when the Pi is busy with WiFi or the card.** V1.42, which is not released yet, says that it cures this | Send files only after `*BYE` |
| **Other people on the network** | Set the web password. Leave out "the RAM probe", new in V1.42, which lets anyone there run code on the Master |

## 7. The order to do it in

Stop at the first thing that is wrong:

1. You prepare the card, set the WiFi and fit the board. Type the password yourself, and don't send it to me.
2. I look at its web page and at `*CAT`, and change nothing.
3. I set the Master for a hard disc, and run `s1hello` to `s7panos`, then the rest of the Panos tests.
4. I time the same commands as on the floppy, and put the results here.
5. I put the Master's settings back, unless you want the hard disc to stay.
