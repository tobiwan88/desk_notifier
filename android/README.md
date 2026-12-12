# Desk Notifier für Android

## Erste Einrichtung

1. `DeskNotifier.apk` auf dem Handy öffnen und installieren (Android 8 oder neuer). Falls Android nachfragt, die Installation für die verwendete Datei-App erlauben. Die Erlaubnis lässt sich danach wieder ausschalten.
2. Notifier einschalten, Bluetooth aktivieren und in der App **Geräte suchen** antippen. Den Zugriff auf Geräte in der Nähe erlauben. Bis Android 11 braucht die Bluetooth-Suche die Standortberechtigung und einen eingeschalteten Standort.
3. Das gewünschte Gerät auswählen. Beim ersten Verbinden die sechs Ziffern vom runden Display in die Android-Kopplungsanfrage eingeben. Falls der Dialog fehlt, die Benachrichtigungen öffnen.
4. **WLANs suchen** antippen und das 2,4-GHz-Netz auswählen. Alternativ den Namen exakt eingeben. Passwort eintragen und **Mit WLAN verbinden** antippen. Der Notifier speichert die neuen Daten sofort, auch wenn das Passwort falsch ist. Die App speichert das Passwort nicht dauerhaft.
5. Auf **Verbunden mit …** und die IP-Adresse warten. Falls nach 30 Sekunden noch keine Bestätigung erscheint, **Status aktualisieren** oder das Passwort erneut eingeben.
6. **Nächste Seite** ausprobieren. Mit aktueller Firmware funktionieren der Seitenwechsel und **Lüftungserinnerung pausieren** (15 Minuten) direkt per Bluetooth, auch schon vor der WLAN-Einrichtung.
7. Wenn das Gerät im WLAN ist, lässt sich **Über Bluetooth steuern** abwählen. Für die WLAN-Steuerung und **Gerät im Browser öffnen** das Handy ins gleiche WLAN bringen. Danach **Verbindung trennen**, damit sich ein anderes Handy verbinden kann. Das WLAN bleibt eingerichtet.

Die Einrichtung funktioniert ohne Internet über den [BLE-Dienst](../setup/README.md). Jeweils ein Handy kann verbunden sein. Nach fünf fehlgeschlagenen Kopplungen pausiert die Suche am Gerät für fünf Minuten. Bei einer veralteten Kopplung das Gerät in den Android-Bluetooth-Einstellungen entfernen und in der App erneut suchen.

Bei älterer Firmware oder abgewählter Bluetooth-Steuerung nutzen die Tasten die lokale HTTP-API mit der Standardeinstellung `auth open`. Sie benötigen ein vertrauenswürdiges WLAN ohne Geräteisolation. Bei aktivierter Token-Pflicht die Weboberfläche verwenden. Das WLAN-Passwort wird ausschließlich über die gekoppelte BLE-Verbindung übertragen.

## Zurück zur Übersicht

**← Übersicht** im Besuch oder **← Zurück zur Übersicht** am Gerät trennt die aktuelle Bluetooth-Verbindung und zeigt wieder die letzte Geräteliste. **Geräte suchen** aktualisiert die Liste. Die Android-Zurück-Geste führt vom Besuch zum Gerät und von dort zur Übersicht.

## Zu Besuch

Nach dem Verbinden auf **Hase besuchen**, **Hirsch besuchen** oder den entsprechenden Tiernamen tippen. Über Bluetooth funktioniert der Besuch ohne gemeinsames WLAN. Bei abgewählter Bluetooth-Steuerung nutzt die App das lokale WLAN. Nach einem Kaltstart braucht der Notifier für Tagesaktionen und Käufe zuerst eine synchronisierte Uhr.

Füttern, Kaffeepause, Feiern, Streicheln, Spielen, Gießen, Gute Nacht und Geschenke lösen Reaktionen auf dem runden Display aus. Ein Häkchen zeigt heutige Aktionen. Jedes Tier behält seinen eigenen Namen, Freundschaftsstand, Geschenke und Münzen. Der Shop öffnet mit fünf Herzen. In der Garderobe sind die heute verwendeten Gegenstände markiert. **Aktualisieren** lädt auch Änderungen von anderen Handys. Der Button zum Besuchen erscheint ab Firmware mit `visit: 1`.

## Gestaltung

Das adaptive App-Symbol basiert auf dem Chip-Waveform-Icon von TRMK. Ab Android 13 gibt es auch eine monochrome Variante für eingefärbte App-Symbole. Sora, Inter und Fira Code liegen mit ihren OFL-Lizenzen in [assets/fonts](assets/fonts).

## Build

```sh
./android/build.sh
adb install -r android/build/DeskNotifier.apk
```

Benötigt JDK 17 oder neuer, Android SDK Platform 35 und Build Tools 35.0.0. Das Skript nutzt die macOS-Standardpfade von Android Studio oder die Umgebungsvariablen `JAVA_HOME` und `ANDROID_HOME`. Die APK wird mit dem lokalen Android-Debugschlüssel signiert. Für Updates denselben Schlüssel verwenden.
