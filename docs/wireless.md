# Wireless CarPlay

Experimental, and off by default. New in 2.0. The iPhone finds the app over Bluetooth, and CarPlay itself goes over the Wi-Fi hotspot of the car.

Since 2.0.8 the app also offers the iPhone the kinds of sound it wants over Wi-Fi. If you hear nothing, use the cable and [tell us](https://github.com/klusekP/SensusCarPlay-Source/issues/14).

## Before the first time

- Turn on the car's Wi-Fi hotspot. The car does not have to be online.
- Pair the iPhone with the car over Bluetooth.
- Keep Bluetooth and Wi-Fi on in the iPhone.

## Turn it on

<img src="wireless-setting.png" width="380" alt="Settings, General: the switch Wireless CarPlay is on">

1. Open **Settings** at the top right and stay on **General**.
2. Turn on **Wireless CarPlay** and tap **Done**.

While it is on, the app does not look for an iPhone on the cable. Turn it off to use the cable again.

With **Start with the car** on as well, the app looks for your iPhone by itself about a minute after the car is started. Connect once by hand first, so that the app knows the iPhone.

## Connect

| | |
|---|---|
| <img src="wireless-start.png" width="300" alt="Connect wirelessly, with the button Connect"> | **1. Tap Connect.** No cable is needed. |
| <img src="wireless-hotspot.png" width="300" alt="Preparing the hotspot, with the list of four steps"> | **2. Wait for the hotspot.** The list shows how far it is. The app turns the car's hotspot off and on by itself, and does so again if the iPhone does not come. |
| <img src="wireless-iphone-wifi.png" width="300" alt="Restart the iPhone's Wi-Fi, with the button iPhone Wi-Fi is on again"> | **3. Only if the app asks for it:** turn Wi-Fi off in the iPhone's settings, wait 5 seconds and turn it on. Then tap **iPhone Wi-Fi is on again**. |
| <img src="wireless-bluetooth.png" width="300" alt="Connect the iPhone, the step iPhone on Bluetooth is in progress"> | **4. Connect the iPhone over Bluetooth.** An iPhone that has connected before is called by the car, and there is nothing to do. The first time, or if nothing happens, open **Settings > Bluetooth** on the iPhone and tap the car. If it is connected already, disconnect it and tap it again. |
| <img src="wireless-found.png" width="300" alt="iPhone found, the step iPhone on Wi-Fi is in progress"> | **5. Keep the iPhone unlocked.** It now changes over to Wi-Fi. |
| <img src="wireless-connected.png" width="300" alt="Connected, all four steps are ready"> | **6. Connected.** CarPlay opens. To end it, turn Wi-Fi off in **Settings > Wi-Fi** on the iPhone, or switch the car off. The app then shows **Disconnect**; tap it, and the car gets its own internet back. |

## If the iPhone does not answer

<img src="wireless-pair-again.png" width="380" alt="Pair the iPhone again, with what to do">

After about 45 seconds without an answer the app asks you to pair the iPhone again:

1. On the iPhone open **Settings > Bluetooth**, tap the **i** next to the car and choose **Forget This Device**.
2. Pair it with the car again. The app goes on by itself. If the attempt has ended, tap **Try again**.

## Good to know

- While CarPlay runs without a cable, the car's own internet over its SIM card is off. It comes back when you disconnect. Turning it on in the car's menu ends CarPlay.
- If something does not work, save the report with **Settings > Test > Save to USB** and add it to [the issue about wireless CarPlay](https://github.com/klusekP/SensusCarPlay-Source/issues/14). Look through it before you post it.
