3D-Modelle fuer die Controllerplatine
=====================================

In dieser Projektkopie sind die 3D-Zuordnungen fuer folgende Bauteile ergaenzt:

  U3  Pico 2 (SC1631)                  Pico2_SC1631_SMD
  U6  RECOM RAC10-12DK                 RAC10_12DK_approx
  J6  RND 205-00067, 2-polig          TerminalBlock_RND_205_00067_approx
  U8  MCP1781-5002H/DC, N7X           MCP1781_N7X_SOT2235
  U5, U10  74HCT245, SO-20             SO-20_5.3x12.6mm_P1.27mm_approx

Jedes Modell ist als STEP (.step) und farbiges VRML (.wrl) vorhanden.
Die Board-Datei verweist projekt-relativ auf den Ordner 3dmodels.
KiCad kann beim STEP-Export gleichnamige STEP-Dateien verwenden.
Auch die zwei projektspezifischen Footprints in Library.pretty wurden
um die Modellzuordnung ergaenzt.

Anwendung:
  1. Das gesamte Verzeichnis "Controller" an einem beliebigen Ort entpacken.
  2. Controller.kicad_pro in KiCad 10 oeffnen.
  3. Im PCB-Editor den 3D-Viewer oeffnen.

Die Kupferlagen, Netze und Bauteilpositionen wurden NICHT veraendert.
Die Originaldatei Controller(4).zip wurde nicht ueberschrieben.

Korrektur der 3D-Ausrichtung:
  - U3 (Pico 2) und U8 (MCP1781) wurden in ihren 3D-Zuordnungen
    jeweils um 180 Grad um die Z-Achse gedreht.
  - U6 (RAC10) wurde im 3D-Modell entlang der lokalen Y-Achse
    gespiegelt. So entsprechen Gehaeuseumriss und beide Reihen der
    Kontaktstifte den Koordinaten des KiCad-Footprints. Der vorher
    sichtbare Versatz ist damit behoben.

Wichtige Genauigkeitsgrenzen:
  - Alle fuenf Modelltypen sind vereinfachte, selbst erzeugte 3D-Darstellungen.
    Sie ersetzen keine verbindlichen Herstellerzeichnungen.
  - U3: Leiterplatten-Aussenmass 21 x 51 mm nach Raspberry Pi Pico 2,
    weitere Bauteile und USB-Port fuer die Darstellung angenaehert.
  - U6: 52,5 x 27,4 x 23 mm nach RECOM RAC10-K/277. Die PCB verwendet
    den Footprint RAC20-xxDK, dessen 5 Padpositionen zum betrachteten
    RAC10-K/277-Pinraster passen. Der konkrete bestellte RAC10-12DK
    (ohne Zusatz /277) muss auf Gehaeusehoehe, Pinbelegung und elektrische
    Daten geprueft werden.
  - J6: Grundflaeche 15 x 10,3 mm passend zum RND-205-00067-Footprint;
    die Hoehe und Schraubengeometrie sind fuer die Vorschau angenaehert.
  - U8: Naeherungsmodell des 6-Pad-Gehaueses SOT-223-5 (N7X).
  - U5/U10: SO-20-Gehausemodell mit 5,3 x 12,6 mm Kunststoffkoerper
    und 20 Anschluessen im Raster 1,27 mm, abgestimmt auf das
    verwendete Package_SO-Footprint. Die zuvor referenzierte KiCad-
    Standarddatei ist im offiziellen 3D-Modellkatalog nicht enthalten.
    Das neue Projektmodell ist deshalb lokal hinterlegt; Aussenformen
    und Bauhoehe sind angenaehert.

Bei der 230-V-Seite U6/J6 muessen die realen Bauteildaten, Isolations-
abstaende und fertigungstechnischen Vorgaben separat geprueft werden.
Eine passende 3D-Ansicht ist KEIN Nachweis elektrischer Sicherheit.

Herstellerquellen (fuer Massangaben und ggf. exakte CAD-Modelle):
  https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html
  https://pip.raspberrypi.com/categories/1005-raspberry-pi-pico-2
  https://recom-power.com/en/products/ac-dc-power-supplies/ac-dc-pcb-mounted/rec-p-RAC10-12DK!s277.html
  https://cdn-reichelt.de/documents/datenblatt/C151/RND_205-00067_DB_EN.pdf
  https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP1781-200-mA-High-Voltage-Automotive-LDO-DS20007050.pdf
