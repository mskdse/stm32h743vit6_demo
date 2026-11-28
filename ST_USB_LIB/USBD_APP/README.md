# USB device application layer

Set `USBD_APP_USE_CDC`, `USBD_APP_USE_MSC`, and `USBD_APP_USE_HID` in `USBD_OPTS.h`, then rebuild. Exactly one must be `1`; selecting multiple or none produces a preprocessing error. `main.c` calls `USBD_APP_Init()` once after the RTOS scheduler starts.

## CDC

Include `usbd_cdc_app.h`. `USBD_CDC_APP_Open()` returns the single local descriptor `USBD_CDC_APP_FD` when the host has configured the USB device. `USBD_CDC_APP_Read()` and `USBD_CDC_APP_Write()` are nonblocking: they return a byte count, or `-1` and set `errno`. A busy transmitter or no received data sets `EAGAIN`. A write accepts at most 1024 bytes; call again for the remainder. `USBD_CDC_APP_Close()` releases the local descriptor without disconnecting USB. Use these calls from one task.

The CDC class interface still owns the USB receive and transmit buffers. The application read function stages one received packet so a short caller buffer does not discard its remaining bytes.

## MSC

`usbd_msc_app.h` exposes `USBD_MSC_APP_Init()` and `USBD_MSC_APP_IsConfigured()`. Initialization checks the SPI W25Q128 ID before starting USB. The storage callbacks expose 4096 blocks of 4096 bytes, matching the existing FatFs `diskio.c` geometry. USB FS runs below the SPI/DMA interrupt priorities so flash transfers can complete inside MSC callbacks.

Do not mount the same W25Q128 through MCU FatFs while the USB host controls it. Changing the selected class requires a rebuild and firmware download.

## HID keyboard and mouse

Select only `USBD_APP_USE_HID = 1` and rebuild. One HID interface has two top-level collections: keyboard report ID 1 (9 bytes including ID) and mouse report ID 2 (5 bytes including ID). The full-speed interrupt IN endpoint is 9 bytes, polled every 1 ms. Windows identifies two HID devices using VID 0483 and PID 5711. This sample PID avoids a preinstalled driver binding on the test PC.

Include `usbd_hid_app.h`. Call `USBD_HID_APP_KeyboardReport()` for all six usages or `USBD_HID_APP_KeyboardKey()` for individual press/release. `USBD_HID_APP_KeyboardModifiers()` sets the eight modifier bits. `USBD_HID_APP_MouseReport()` accepts three button bits, relative X/Y movement, and wheel steps; convenience setters are also available. Call `USBD_HID_APP_prc_1ms()` once per RTOS tick from the same task as all setters. A setter updates queued state; it does not wait for USB transmission.

The `usbd_hid_test.c` demo is enabled from `main.c` only in HID mode. It simulates HID usages 0x04 through 0x7F with press, hold, and release, plus four-way mouse movement, left/right buttons, and both wheel directions. It waits 3 seconds after USB configuration before sending. The demo uses no physical input. To use your own reports, remove the `USBD_HID_TEST_Init()` and `USBD_HID_TEST_prc_1ms()` calls in `main.c`, then call your setters and `USBD_HID_APP_prc_1ms()` from one task.

The Windows monitor is in `HID_Windows_Test`. Run `HidMonitor.exe` to display input only from VID 0483 / PID 5711. Run `build.ps1` to rebuild it with the installed .NET Framework compiler. The optional `--log path` argument writes received events to a text file.
