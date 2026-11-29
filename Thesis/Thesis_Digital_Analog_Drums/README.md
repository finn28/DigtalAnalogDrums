# Bachelorarbeit – Digital Analog Drums

Dies ist die neue LaTeX-Arbeitsvorlage für Finn Steinkes Bachelorarbeit.
Seitenlayout, LaTeX-Konfiguration und HAW-Kiel-Logo stammen aus der früheren
Arbeit `Thesis.zip`. Titel, Studiendaten, Prüfende, Bearbeitungszeitraum und
Kapitelstruktur stammen aus dem Thesis-Proposal.

## Projekt öffnen und PDF erstellen

1. Das Verzeichnis in VS Code mit LaTeX Workshop oder einem LaTeX-Editor öffnen.
2. `main.tex` als Hauptdatei verwenden.
3. Mit `latexmk -pdf main.tex` kompilieren. Mit installiertem `biblatex`
   wird `biber` verwendet, andernfalls klassisches BibTeX.
4. Das Ergebnis steht anschließend in `main.pdf`.

**VS Code unter Windows:** Bei MiKTeX 2026 muss die Sprache im modernen
Babel-Modus als `german` eingetragen sein. Die Vorlage ist bereits entsprechend
konfiguriert. Falls LaTeX Workshop nach dem Aktualisieren trotzdem die alten
Meldungen anzeigt, die Hilfsdateien mit `LaTeX Workshop: Clean up auxiliary
files` löschen und `main.tex` erneut mit dem Standard-Rezept `latexmk` bauen.
Für das Literaturverzeichnis mit `biblatex` wird außerdem `biber` benötigt.

### LaTeX-Beispiele ausprobieren

Im Hauptdokument steht jetzt ein zusätzliches Kapitel im **Anhang B** mit
kopierfertigen Vorlagen aus typischen Kapiteln der früheren Arbeit. Die
LaTeX-Quelldatei dazu ist `content/backmatter/latex_beispiele.tex`.
Es enthält:

- Einzelbild mit Bildunterschrift und `\label`
- Zwei Bilder nebeneinander (`subfigure`), z. B. PCB-Vorder- und Rückseite
- Vergleichstabelle mit `tabular*` und `booktabs`
- Tabelle mit langen Beschreibungen (`tabularx`)
- Mehrseitige Bauteilliste (`longtable`)
- Formeln, C++-Quellcode, Listen und Verweise auf Abbildungen und Quellen

Die gleiche Sammlung steht weiterhin in `beispiele.tex` als separates
Übungsdokument. Mit `latexmk -pdf beispiele.tex` erstellst du `beispiele.pdf`.
Die Beispielbilder befinden sich in `images/beispiele/`; sie sind nur
Anschauungsmaterial aus der älteren Arbeit und keine Ergebnisse der Thesis.

**So übernimmst du eine Vorlage:** In `content/backmatter/latex_beispiele.tex`
die vollständige
`figure`-, `table`- oder andere Umgebung kopieren und in das gewünschte
Kapitel unter `content/mainmatter/` einfügen. Bildpfad, Beschriftung und
`\label{...}` anpassen. Jeder `\label`-Name darf im Hauptdokument nur einmal
vergeben werden. LaTeX nummeriert Tabellen, Abbildungen und Gleichungen selbst.

**Vor der Abgabe** in `main.tex` die Zeile
`\input{content/backmatter/latex_beispiele}` auskommentieren, damit die
Beispiele nicht in der endgültigen Bachelorarbeit erscheinen.

### Formelzeichen und Abkürzungen pflegen

Direkt nach dem Inhaltsverzeichnis steht das einseitig angelegte
`Verzeichnis der Formelzeichen und Abkürzungen`. Es ist in lateinische und
griechische Formelzeichen, Indizes und Abkürzungen gegliedert, wie im
angehängten alten Projekt. Die Beispielsymbole beziehen sich auf die
Drum-Schaltung und sind in `content/frontmatter/nomenclature.tex` editierbar.
Bitte nur tatsächlich verwendete Zeichen und Kürzel in der Abgabe belassen.

## Wo welche Angaben stehen

| Datei | Inhalt |
| --- | --- |
| `config/metadata.tex` | Titel, Autor, Matrikelnummer, Studiengang, Prüfer, Beginn und Ende |
| `config/preamble.tex` | Layout, Schrift, Seitenränder, Pakete, Kopf-/Fußzeile |
| `content/frontmatter/title.tex` | Optische Gestaltung der Titelseite |
| `content/frontmatter/nomenclature.tex` | Formelzeichen, Indizes und Abkürzungen nach dem Inhaltsverzeichnis |
| `content/mainmatter/01_*.tex` bis `09_*.tex` | Kapitel und Unterkapitel der Gliederung |
| `content/backmatter/bibliography.bib` | Literaturangaben aus dem Proposal |
| `content/backmatter/anhang.tex` | Anhang mit Bauteilliste |
| `content/backmatter/latex_beispiele.tex` | Beispielkapitel als zusätzlicher Anhang in `main.pdf` |
| `beispiele.tex` | Kopierfertige LaTeX-Vorlagen als separates Beispieldokument |

Die Kapitel sind absichtlich noch leer. Der Text des alten Projektberichts
wurde nicht in die neue Bachelorarbeit übernommen.

## Vor der Abgabe prüfen

- Der Arbeitstitel ist wortgetreu aus dem Proposal übernommen; ggf. mit der
  offiziellen Anmeldung abgleichen.
- Matrikelnummer `933087` stammt aus der alten Arbeit, da sie nicht auf dem
  Proposal-Deckblatt stand.
- Literaturangaben vervollständigen und korrekt zitieren. `\nocite{*}` in
  `config/preamble.tex` später entfernen: Derzeit druckt es alle Quellen
  ohne Textverweis.
- Hochschulvorgaben zu Titelseite, Eigenständigkeitserklärung und Form vor
  der Abgabe prüfen und bei Bedarf ergänzen.
