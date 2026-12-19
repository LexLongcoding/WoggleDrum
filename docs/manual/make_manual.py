#!/usr/bin/env python3
# Copyright (C) 2026 LexLongcoding
# SPDX-License-Identifier: AGPL-3.0-or-later
"""
Builds docs/WoggleDrum-User-Manual.pdf.

The engine list is read from Source/Engines/EngineCatalog.h, the kits from Source/Kits.cpp and the version from
CMakeLists.txt, so the manual stays in step with the plugin. Screenshots: docs/images (made by SynthPaintBench).
Requires: pip install reportlab.   Run from anywhere:  python3 docs/manual/make_manual.py
"""
import os, re
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Table, TableStyle, Image,
                                PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "docs", "WoggleDrum-User-Manual.pdf")
IMG = os.path.join(ROOT, "docs", "images")
VERSION = re.search(r"project\(\$\{PRODUCT_TARGET\} VERSION ([0-9.]+)\)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)

FONTS = os.path.join(ROOT, "Resources", "Fonts")
pdfmetrics.registerFont(TTFont("Disp", os.path.join(FONTS, "DecuDisplay-Bold.ttf")))
pdfmetrics.registerFont(TTFont("DispBlack", os.path.join(FONTS, "DecuDisplay-Black.ttf")))
pdfmetrics.registerFont(TTFont("Mono", os.path.join(FONTS, "ShareTechMono-Regular.ttf")))

NIGHT  = colors.HexColor("#12142C")
PLUM   = colors.HexColor("#3D2A4E")
EMBER  = colors.HexColor("#A65A3E")
GOLD   = colors.HexColor("#C98A2E")
CORAL  = colors.HexColor("#D9734E")
SKY    = colors.HexColor("#5F8FC8")
SEA    = colors.HexColor("#4E9C8A")
INK    = colors.HexColor("#1C1A2E")
SOFT   = colors.HexColor("#FBF4EC")
RULE   = colors.HexColor("#E8DCCF")
MUTED  = colors.HexColor("#6B6478")
CREAM  = colors.HexColor("#F4EADB")

S = {
    "h1":   ParagraphStyle("h1", fontName="Disp", fontSize=20, leading=24, textColor=INK, spaceBefore=4, spaceAfter=10),
    "h2":   ParagraphStyle("h2", fontName="Disp", fontSize=13, leading=17, textColor=CORAL, spaceBefore=12, spaceAfter=5),
    "h3":   ParagraphStyle("h3", fontName="Helvetica-Bold", fontSize=10.5, leading=14, textColor=INK, spaceBefore=8, spaceAfter=3),
    "body": ParagraphStyle("body", fontName="Helvetica", fontSize=9.8, leading=13.8, textColor=INK, spaceAfter=6),
    "bul":  ParagraphStyle("bul", fontName="Helvetica", fontSize=9.8, leading=13.6, textColor=INK, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=8.8, leading=11.2, textColor=INK),
    "cellb":ParagraphStyle("cellb", fontName="Helvetica-Bold", fontSize=8.8, leading=11.2, textColor=INK),
    "head": ParagraphStyle("head", fontName="Mono", fontSize=8.8, leading=11, textColor=colors.white),
    "cap":  ParagraphStyle("cap", fontName="Helvetica-Oblique", fontSize=8.6, leading=11, textColor=MUTED, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10),
    "note": ParagraphStyle("note", fontName="Helvetica", fontSize=9.2, leading=12.8, textColor=INK),
    "toc":  ParagraphStyle("toc", fontName="Helvetica", fontSize=10.5, leading=18, textColor=INK),
}

def P(t, s="body"): return Paragraph(t, S[s])
def bullets(items): return [Paragraph(i, S["bul"], bulletText="\u2022") for i in items]
def mono(t): return f"<font face='Mono'>{t}</font>"

def table(rows, widths, head_color=PLUM):
    data = [[Paragraph(c, S["head"]) for c in rows[0]]]
    for r in rows[1:]:
        data.append([Paragraph(str(c), S["cellb"] if i == 0 else S["cell"]) for i, c in enumerate(r)])
    t = Table(data, colWidths=widths, repeatRows=1)
    t.setStyle(TableStyle([
        ("BACKGROUND", (0, 0), (-1, 0), head_color),
        ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, SOFT]),
        ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
        ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5),
    ]))
    return t

def shot(name, caption, width=6.9 * inch):
    path = os.path.join(IMG, name)
    img = Image(path, width=width, height=width * 900.0 / 1440.0)
    return KeepTogether([img, P(caption, "cap")])

def note(text, color=GOLD):
    t = Table([[Paragraph(text, S["note"])]], colWidths=[6.9 * inch])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), SOFT), ("LINEBEFORE", (0, 0), (0, -1), 3, color),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("TOPPADDING", (0, 0), (-1, -1), 6),
                           ("BOTTOMPADDING", (0, 0), (-1, -1), 6)]))
    return t

# ---- data from the source ------------------------------------------------------------------------------
cat = open(os.path.join(ROOT, "Source", "Engines", "EngineCatalog.h")).read()
ENGINES = []
for m in re.finditer(r'\{\s*"([A-Z0-9 \-]+)",\s*"([A-Z0-9 \-]+)",\s*Family::(\w+),\s*\w+,\s*\{([^}]*)\},\s*"([^"]+)"\s*\}', cat):
    knobs = [k.strip().strip('"') for k in m.group(4).split(",")]
    ENGINES.append((m.group(1), m.group(3), [k for k in knobs if k and k != "nullptr"], m.group(5)))
assert len(ENGINES) == 17, len(ENGINES)

kits_src = open(os.path.join(ROOT, "Source", "Kits.cpp")).read()
KITS = re.findall(r'Kit kit \{ "([^"]+)", "([^"]+)"', kits_src)
assert len(KITS) == 15, len(KITS)

# ---- page decoration -------------------------------------------------------------------------------------
def cover(canvas, doc):
    w, h = letter
    canvas.saveState()
    steps = 60
    top, mid1, mid2, bottom = (0x0f, 0x12, 0x30), (0x22, 0x1f, 0x45), (0x5b, 0x34, 0x49), (0xa6, 0x5a, 0x3e)
    for i in range(steps):
        t = i / (steps - 1)
        if t < 0.45: a, b, u = top, mid1, t / 0.45
        elif t < 0.8: a, b, u = mid1, mid2, (t - 0.45) / 0.35
        else: a, b, u = mid2, bottom, (t - 0.8) / 0.2
        c = [int(a[k] + (b[k] - a[k]) * u) / 255.0 for k in range(3)]
        canvas.setFillColorRGB(*c)
        canvas.rect(0, h - (i + 1) * h / steps, w, h / steps + 1, stroke=0, fill=1)
    for r, a in ((260, 0.10), (170, 0.14), (95, 0.22)):
        canvas.setFillColorRGB(1.0, 0.75, 0.45, alpha=a)
        canvas.circle(w / 2, -20, r, stroke=0, fill=1)
    canvas.setFillColor(CREAM)
    canvas.setFont("DispBlack", 40)
    canvas.drawCentredString(w / 2, h - 2.0 * inch, "WOGGLE DRUM")
    canvas.setFont("Mono", 12)
    canvas.setFillColor(colors.HexColor("#FFD3A8"))
    canvas.drawCentredString(w / 2, h - 2.4 * inch, "BRAIDS // PLAITS // PEAKS  +  WOGGLE BUG")
    canvas.setFont("Mono", 10)
    canvas.drawCentredString(w / 2, h - 2.68 * inch, f"USER MANUAL  //  v{VERSION}")
    canvas.restoreState()

def page(canvas, doc):
    w, h = letter
    canvas.saveState()
    canvas.setFillColor(NIGHT)
    canvas.rect(0, h - 0.42 * inch, w, 0.42 * inch, stroke=0, fill=1)
    canvas.setFillColor(GOLD)
    canvas.rect(0, h - 0.45 * inch, w, 0.03 * inch, stroke=0, fill=1)
    canvas.setFont("Disp", 9)
    canvas.setFillColor(CREAM)
    canvas.drawString(0.8 * inch, h - 0.27 * inch, "WOGGLE DRUM")
    canvas.setFont("Mono", 8.5)
    canvas.drawRightString(w - 0.8 * inch, h - 0.27 * inch, f"USER MANUAL  //  v{VERSION}")
    canvas.setFillColor(MUTED)
    canvas.drawCentredString(w / 2, 0.45 * inch, str(doc.page))
    canvas.restoreState()

doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=0.8 * inch, rightMargin=0.8 * inch, topMargin=0.75 * inch,
                      bottomMargin=0.75 * inch, title="Woggle Drum - User Manual", author="LexLongcoding")
frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
cover_frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height - 2.9 * inch, id="c")
doc.addPageTemplates([PageTemplate("cover", [cover_frame], onPage=cover), PageTemplate("page", [frame], onPage=page)])

st = []
# ---- cover -------------------------------------------------------------------------------------------------
st.append(Spacer(1, 0.3 * inch))
st.append(Image(os.path.join(IMG, "view_pad.png"), width=6.9 * inch, height=6.9 * inch * 900 / 1440))
st.append(Spacer(1, 0.25 * inch))
st.append(Paragraph("<font color='#F4EADB'>A 16-pad drum synthesizer built on the original Mutable Instruments Braids, "
                    "Plaits and Peaks code, with a Woggle Bug random voltage generator and two LFOs to modulate every "
                    "control. VST3 + Standalone for Windows and Linux. Free and open source.</font>",
                    ParagraphStyle("cov", parent=S["body"], alignment=TA_CENTER, fontSize=10.5, leading=15)))
st.append(NextPageTemplate("page"))
st.append(PageBreak())

# ---- contents ------------------------------------------------------------------------------------------
st.append(P("Contents", "h1"))
for line in ["1  Welcome", "2  Installing", "3  First sounds in five minutes", "4  The editor", "5  Pads and engines",
             "6  The engines and their controls", "7  The Woggle Bug and the LFOs", "8  CV: modulating any control",
             "9  Rack view", "10  The sequencer (SEQ VIEW)", "11  Kits, patches and voices", "12  Pads, keyboards and MIDI learn",
             "13  Outputs, CPU and tips", "14  Credits and licence"]:
    st.append(P(line, "toc"))
st.append(PageBreak())

# ---- 1 welcome ----------------------------------------------------------------------------------------
st.append(P("1  Welcome", "h1"))
st.append(P("Woggle Drum is a drum machine whose sounds come straight from three Eurorack modules by Mutable "
            "Instruments. Their firmware is open source, and Woggle Drum compiles it <b>unchanged</b>: Braids' percussion "
            "shapes, Plaits' noise and percussion bank, and Peaks' drum generators. Each runs at its own sample rate and "
            "is driven the way its firmware drives it, so the sounds are the modules' own."))
st.append(P("On top of that is a modulation section modelled on the Wogglebug, the classic random voltage "
            "generator. It has stepped, smooth, woggling, burst and clock outputs (only its control outputs), plus two "
            "LFOs. Any engine control on any pad can take one of them as its CV."))
st += bullets([
    "<b>16 pads</b> in the Groove Agent / General MIDI layout. Every pad is named after its GM drum and sounds like it.",
    "<b>17 engines</b>, any of them on any pad: Braids BELL, DRUM, KICK, CYMB, SNAR; Plaits Granular, Noise, Particle, "
    "String, Modal, Bass Drum, Snare, Hi-Hat (OUT or AUX); Peaks BD, SD, FM Drum, Hi-Hat.",
    "<b>All of each module's controls</b> on the right of PAD VIEW, Braids' hidden settings menu included.",
    "<b>Woggle Bug + 2 LFOs</b>, each free-running or synced to the DAW or to the drum machine's clock.",
    "<b>A CV input on every control</b>: pick a source and a depth.",
    "<b>Step sequencer</b>: 16 patterns, a separate length on every line (polymeter), song mode.",
    "<b>INIT + 15 factory kits</b>, patch saving, MIDI learn for pads and knobs, one output per pad.",
])

# ---- 2 installing -------------------------------------------------------------------------------------
st.append(P("2  Installing", "h1"))
st.append(P("Download the zip (Windows) or tar.gz (Linux) for your system from the GitHub release page. Each contains "
            "the VST3 plug-in, the Standalone app, an INSTALL file and this manual."))
st.append(table([["SYSTEM", "VST3", "STANDALONE"],
                 ["Windows 10/11 (64-bit)", mono("Woggle Drum.vst3") + " folder into " + mono("C:\\Program Files\\Common Files\\VST3\\") + ", then rescan in your DAW.",
                  mono("Woggle Drum.exe") + ": double-click. If Windows says it protected your PC: More info -> Run anyway."],
                 ["Linux (x86_64)", mono("Woggle Drum.vst3") + " into " + mono("~/.vst3/") + ".",
                  mono("./\"Woggle Drum\"") + "; choose ALSA or JACK under Options -> Audio/MIDI Settings."]],
                [1.45 * inch, 2.75 * inch, 2.7 * inch]))
st.append(Spacer(1, 6))
st.append(P("In the Standalone, open <b>Options -> Audio/MIDI Settings...</b> to pick your audio output and tick your "
            "pad controller or keyboard under <i>Active MIDI inputs</i>. Your patches and pattern files are shared "
            "between the plug-in and the Standalone (" + mono("%APPDATA%\\WoggleDrum") + " on Windows, " +
            mono("~/.config/WoggleDrum") + " on Linux)."))

# ---- 3 quick start ------------------------------------------------------------------------------------
st.append(P("3  First sounds in five minutes", "h1"))
st += bullets([
    "<b>1. Hit the pads.</b> In PAD VIEW, click any pad to hear it, or play notes 36-51 from a controller. The selected pad's "
    "engine and controls fill the right side.",
    "<b>2. Change a sound.</b> Right-click a pad and choose another engine (e.g. Braids KICK on the Kick pad), or use the "
    "engine box above the knobs.",
    "<b>3. Shape it.</b> Turn the knobs. The labels tell you what each one does for this engine. Double-click a knob to reset it.",
    "<b>4. Wake the Woggle Bug.</b> Click the CV chip under a knob (it says " + mono("CV --") + ") and pick " +
    mono("WB WOGGLE") + ". Turn the small depth knob next to the chip. The knob's ring now shows the modulation moving.",
    "<b>5. Program a beat.</b> In SEQ VIEW, click cells and press PLAY (or play your DAW). Give the closed hat a length "
    "of 7 to hear the polymeter.",
    "<b>6. Try the kits.</b> Click the LCD in the header (" + mono("PATCH 01 // INIT") + ") and pick a factory kit. "
    "WOGGLE MACHINE and CHAOS CHOIR show what the modulation can do.",
])

# ---- 4 editor -----------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("4  The editor", "h1"))
st.append(P("Four views, switched with the tabs in the header and remembered with your project. Resize the window from "
            "the bottom-right corner; the size is saved too."))
st.append(table([["HEADER", "WHAT IT DOES"],
                 ["RACK VIEW", "All 16 voices as strips: engine, main knobs, a trigger pad (section 9)."],
                 ["PAD VIEW", "The 4x4 pads, the selected pad's full controls and the CV sources (section 5)."],
                 ["SEQ VIEW", "The step sequencer (section 10)."],
                 ["WOGGLE BUG", "The Woggle Bug, LFO 1, LFO 2 and the list of CV routings (section 7)."],
                 ["OUT", "Output level with meters. Output protection (a soft limiter) is always on."],
                 ["LCD + arrows", "The current patch (a * means changed). Click for the patch menu; arrows step through patches. "
                  "It briefly shows a knob's value while you turn it."],
                 ["PAD LAYOUT...", "Which MIDI notes play the pads (section 12)."],
                 ["MIDI LEARN", "Assign notes to pads and controllers to knobs (section 12)."]],
                [1.5 * inch, 5.4 * inch]))
st.append(Spacer(1, 8))
st.append(P("The look is a sunrise: twilight sky at the top, an ember glow coming up from below. Colours tell you which "
            "module a pad plays: <font color='#D9734E'><b>Braids coral</b></font>, "
            "<font color='#C98A2E'><b>Plaits gold</b></font>, <font color='#5F8FC8'><b>Peaks sky blue</b></font>. "
            "Each modulation source has its own colour too, in its scope, on CV chips and on modulated knobs."))

# ---- 5 pads -------------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("5  Pads and engines", "h1"))
st.append(shot("view_pad.png", "PAD VIEW: the Snare pad selected (Plaits Snare). SNAPPY listens to WB SMOOTH and "
               "TONE to WB WOGGLE: see the CV chips and the coloured arcs on their rings."))
st.append(P("The grid matches Groove Agent and the General MIDI drum map: pad 1 (note 36, C1) is bottom-left, pad 16 "
            "(note 51, D#2) top-right. Each pad shows its number, the last velocity, its name, its engine (in the module's "
            "colour), its note and a level meter."))
st.append(table([["PAD", "NOTE", "NAME", "DEFAULT ENGINE (INIT)"],
                 ["1", "36 C1", "Kick", "Plaits Bass Drum"], ["2", "37 C#1", "Side Stick", "Braids DRUM"],
                 ["3", "38 D1", "Snare", "Plaits Snare"], ["4", "39 D#1", "Hand Clap", "Plaits Particle"],
                 ["5", "40 E1", "Snare 2", "Peaks SD"], ["6", "41 F1", "Low Floor Tom", "Peaks BD"],
                 ["7", "42 F#1", "Closed Hat", "Plaits Hi-Hat"], ["8", "43 G1", "High Floor Tom", "Plaits Bass Drum"],
                 ["9", "44 G#1", "Pedal Hat", "Braids CYMB"], ["10", "45 A1", "Low Tom", "Braids KICK"],
                 ["11", "46 A#1", "Open Hat", "Plaits Hi-Hat"], ["12", "47 B1", "Low-Mid Tom", "Braids KICK"],
                 ["13", "48 C2", "Hi-Mid Tom", "Plaits Bass Drum (AUX)"], ["14", "49 C#2", "Crash", "Braids CYMB"],
                 ["15", "50 D2", "High Tom", "Plaits Modal"], ["16", "51 D#2", "Ride", "Plaits Hi-Hat (AUX)"]],
                [0.5 * inch, 0.8 * inch, 1.7 * inch, 3.9 * inch]))
st.append(P("Closed Hat and Pedal Hat choke the Open Hat (it fades out in about 30 ms), as in a GM kit.", "cap"))
st.append(P("Giving a pad another engine", "h2"))
st += bullets([
    "<b>Right-click the pad</b> (PAD VIEW or a RACK VIEW trigger pad): the menu lists every engine under BRAIDS, PLAITS and PEAKS, with a tick on the current one.",
    "<b>The engine box</b> above the knobs in PAD VIEW lists the same engines.",
    "<b>The engine bar</b> under each strip's title in RACK VIEW.",
])
st.append(P("The pad plays the new engine straight away. Each pad remembers its settings for all three modules, so switching "
            "from Braids KICK to Braids SNAR keeps your Braids settings, and switching back to Plaits finds Plaits as you left it. "
            "The engine is a normal parameter: it is saved in patches and projects and can be automated."))

# ---- 6 engines ----------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("6  The engines and their controls", "h1"))
st.append(P("Knob labels follow the engine. The first line says what the knob does in this model; the small second line "
            "is the name on the module's panel (e.g. Braids KICK's " + mono("DECAY") + " over " + mono("TIMBRE") + ")."))
rows = [["ENGINE", "WHAT IT IS", "MAIN KNOBS (MODULE NAME)"]]
for name, fam, knobs, desc in ENGINES:
    if fam == "Braids": names = ["TIMBRE", "COLOR"]
    elif fam == "Plaits": names = ["HARMONICS", "TIMBRE", "MORPH"]
    else: names = ["KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4"]
    k = ", ".join(f"{a} ({b})" for a, b in zip(knobs, names)) if knobs else "none on the module"
    rows.append([name, desc, k])
st.append(table(rows, [1.35 * inch, 3.15 * inch, 2.4 * inch]))

st.append(P("Braids", "h2"))
st.append(P("Braids runs at 96 kHz in 24-sample blocks, exactly like its firmware's render loop. Besides PITCH, TIMBRE and "
            "COLOR you get the settings normally buried in its menu:"))
st.append(table([["CONTROL", "WHAT IT DOES"],
                 ["PITCH", "Note, C0-C8 (fine steps between). On CYMB it also shortens the decay as it rises."],
                 ["AD ATK / AD DEC", "The internal AD envelope, 0-15 each, retriggered by every hit."],
                 ["AD>FM, AD>TIM, AD>COL", "How much the envelope raises the pitch, TIMBRE and COLOR (0-15)."],
                 ["AD>VCA", "The envelope also shapes the level. <b>CYMB</b> always plays through it (a cymbal that never stops "
                  "is no use on a drum pad), so the switch isn't shown there: set its length with AD DEC."],
                 ["BITS", "Output resolution, 2 to 16 bits (crunchy below 8)."],
                 ["RATE", "Sample-rate reduction, 4 kHz to 96 kHz (aliasing grit)."],
                 ["SIGN", "Braids' signature waveshaper (0-4): a gentle, per-pad unique non-linearity."],
                 ["DRIFT", "Slow random pitch drift, like a warming oscillator (0-4)."]],
                [1.7 * inch, 5.2 * inch]))
st.append(P("Plaits", "h2"))
st.append(P("Plaits runs at 48 kHz in 12-sample blocks. The pad is patched into TRIG and nothing else, so the module's "
            "internal decay envelope drives the three attenuverters and pings the low-pass gate, as on the hardware."))
st.append(table([["CONTROL", "WHAT IT DOES"],
                 ["FREQ", "Pitch, as a note."],
                 ["HARMONICS / TIMBRE / MORPH", "The three main knobs. Their meaning per engine is in the table above."],
                 ["FM ENV, TIMB ENV, MORPH ENV", "The attenuverters (-100 to +100%). With TRIG patched they set how much the "
                  "internal decay envelope sweeps FREQ, TIMBRE and MORPH: an FM ENV of +30% gives a pitch drop on a tom."],
                 ["DECAY, LPG COLOR", "The low-pass gate's decay and its colour (VCA at 0, filter + VCA at 100%). Plaits keeps "
                  "these in a hidden menu. They matter for Granular, Noise and Particle. String and Modal set their decay "
                  "with MORPH, and the three drum models have their own envelopes."],
                 ["OUTPUT", "OUT or AUX. For the drums AUX is a different model: Bass Drum AUX is an oscillator-based "
                  "kick, Snare AUX uses FM sine oscillators and filtered noise, Hi-Hat AUX uses another set of "
                  "ring-modulated square oscillators."]],
                [1.9 * inch, 5.0 * inch]))
st.append(P("Peaks", "h2"))
st.append(P("Peaks' drum mode puts an analog-style bass drum on channel 1 and a snare on channel 2; its source also has an "
            "FM drum and an 808-style hi-hat, included here too. The four knobs are those of one channel in full control mode. "
            "Peaks BD's FREQ covers about a fifth either side of its centre (a low kick to a floor tom). The hi-hat has no controls on the "
            "module: shape it with LEVEL, PAN and the sequencer's velocity."))

# ---- 7 woggle ----------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("7  The Woggle Bug and the LFOs", "h1"))
st.append(shot("view_woggle.png", "WOGGLE BUG view: the Woggle Bug synced to the drum clock at 1/16, LFO 1 and LFO 2, "
               "and the list of routings in the current kit (WOGGLE MACHINE)."))
st.append(P("The Woggle Bug is a clocked random voltage generator. On every clock it takes a new random value, and five "
            "outputs present it in different ways:"))
st.append(table([["OUTPUT", "WHAT IT GIVES"],
                 ["WB STEPPED", "The random value held until the next clock: a new level on every tick."],
                 ["WB SMOOTH", "The same voltage, slewed: it glides to each new value. SMOOTH sets how slowly."],
                 ["WB WOGGLE", "The stepped voltage through a resonant filter: it glides, overshoots and rings before settling. "
                  "WOGGLE sets the resonance (from smooth to wobbly)."],
                 ["WB BURST", "A burst of 2-6 gates when a new value lands high. BURST sets how often (0 = never)."],
                 ["WB CLOCK", "The clock itself, as a square gate."]],
                [1.4 * inch, 5.5 * inch]))
st.append(Spacer(1, 6))
st.append(table([["CONTROL", "WHAT IT DOES"],
                 ["CLOCK RATE", "The free-running clock, 0.05-30 Hz (dimmed while synced)."],
                 ["SYNC", "FREE: CLOCK RATE. DAW: locked to the DAW's bars while it plays, at the DAW's tempo when stopped. "
                  "DRUM CLOCK: locked to the drum machine's own clock (the DAW when it plays, PLAY in SEQ VIEW when it doesn't)."],
                 ["DIVISION", "The clock when synced: 4 bars down to 1/32, triplets and a dotted half."],
                 ["SMOOTH", "Slew time of SMOOTH (2 ms to 4 s) and the speed of WOGGLE."],
                 ["WOGGLE", "Resonance of the WOGGLE output."],
                 ["BURST", "Probability of a burst on each clock."]],
                [1.4 * inch, 5.5 * inch]))
st.append(note("The audio-rate outputs of the original module are left out on purpose: in Woggle Drum the Woggle Bug only "
               "modulates. When synced, its clock (and the LFOs) follow the song position, so they stay on the beat when you loop or jump in your DAW; the random values themselves stay random.", SEA))
st.append(P("LFO 1 and LFO 2", "h2"))
st.append(P("Two classic LFOs. <b>SHAPE</b>: sine, triangle, ramp up, ramp down, square, S+H (a new random level each "
            "cycle) or smooth random. <b>RATE</b> 0.02-40 Hz when free, or <b>SYNC</b> to the DAW / drum clock at a <b>DIVISION</b>. "
            "<b>PHASE</b> shifts the cycle, so two pads (or both LFOs) can move against each other."))

st.append(P("TRIG: letting a source play a pad", "h2"))
st.append(P("Every pad has a <b>TRIG</b> source as well as its controls' CV inputs. When it is set, the pad plays on each rising "
            "edge of that source - with or without the sequencer, the DAW or MIDI, and on top of them. Set it with the <b>TRIG</b> box "
            "next to VOICE PRESETS in PAD VIEW, or under <b>TRIGGER</b> in the pad's right-click menu (PAD VIEW or RACK VIEW)."))
st.append(table([["TRIG", "THE PAD PLAYS..."],
                 ["OFF", "Only from the sequencer, MIDI and clicks (the default)."],
                 ["WB CLOCK", "On every Woggle Bug clock tick: CLOCK RATE when FREE, the DIVISION when synced."],
                 ["WB BURST", "On every gate of a burst: ratchets and rolls whenever a new value lands above the BURST threshold."],
                 ["LFO 1 / 2", "Once per cycle. With SHAPE = SQUARE that is its rising edge; with S+H, each new value."]],
                [1.4 * inch, 5.5 * inch]))
st.append(note("A pad with a TRIG shows its source on the pad (CLK, BRST, LFO1, LFO2) and is listed in WOGGLE BUG view. Hits "
               "from TRIG play at velocity 108 and land within 32 samples of the edge. Ideas: a closed hat on WB CLOCK at 1/16 with WB "
               "STEPPED on its DECAY; a rim on WB BURST for random rolls; a tom on LFO 2 (SQUARE, FREE, 0.7 Hz) drifting against the beat. "
               "TRIG is saved with patches; voice presets leave it alone.", SEA))

# ---- 8 CV -----------------------------------------------------------------------------------------------
st.append(P("8  CV: modulating any control", "h1"))
st.append(P("Every engine control, and every pad's LEVEL and PAN, has its own CV input: a <b>source</b> (one of the seven "
            "outputs, or none) and a <b>depth</b> (-100 to +100%). The CV is added to the knob in its own range, like a CV "
            "input summed with a knob on the module. Bipolar sources (stepped, smooth, woggle, LFOs) push both ways. "
            "BURST and CLOCK only push up. Stepped controls (Braids BITS, RATE, the AD settings, OUTPUT) jump between their steps."))
st += bullets([
    "<b>PAD VIEW:</b> click the chip under a knob (" + mono("CV --") + ") to choose the source; the small knob to its right is the depth. The chip takes the source's colour.",
    "<b>Anywhere:</b> right-click a knob -> CV source / CV depth.",
    "While a CV is working, a dot in the source's colour rides the knob's ring and an arc joins it to the knob's own setting.",
    "WOGGLE BUG view lists every routing in the kit, in the sources' colours.",
])
st.append(note("Ideas: WB STEPPED on a tom's PITCH (each hit a new note); WB WOGGLE on a snare's TONE; WB BURST on a hat's "
               "DECAY (sudden open hits); LFO S+H synced to 1/16 on Braids BITS; WB SMOOTH at depth -20% on LEVEL for drifting "
               "dynamics.", SEA))

# ---- 9 rack -----------------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("9  Rack view", "h1"))
st.append(shot("view_rack.png", "RACK VIEW: every voice at a glance. The engine bar under each name opens the engine menu."))
st.append(P("All 16 voices side by side, pads 1-8 on top and 9-16 below, in the DECU6000 tradition. Each strip shows the pad's "
            "name, its engine (click to change), the engine's main knobs plus LEVEL and PAN, and a trigger pad with its note. "
            "Right-click a knob for MIDI learn and CV. For every control of a pad, select it in PAD VIEW."))

# ---- 10 sequencer -------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("10  The sequencer (SEQ VIEW)", "h1"))
st.append(shot("view_seq.png", "SEQ VIEW: the closed hat runs 7 steps, the ride 5 and the pedal hat 11 against 32-step lines. "
               "Lines take the colour of their pad's module."))
st.append(P("A step sequencer with one line per pad, in pad order, from Decu6000 / Dark Skies. It follows your DAW: press play "
            "and the selected pattern plays in time, loops with the DAW's loop and follows the song position. With the DAW "
            "stopped, PLAY runs it on its own clock."))
st.append(P("Programming steps", "h2"))
st += bullets([
    "Click a cell: off, on (velocity 100), accent (127), off.",
    "Drag sideways to paint along the line; drag up/down on a lit cell to set its velocity.",
    "Right-click a cell for probability (100/75/50/25/10%), roll (x2, x3, x4, x6 or x8 hits inside the step) and shift (up to 7/8 of a step early or late).",
    "A pattern has up to 32 steps; BAR 1 / BAR 2 picks which 16 you see.",
])
st.append(P("Polymeter: a length per line", "h2"))
st.append(P("Every line has its own LEN, 1 to 32 steps. A shorter line simply repeats, so lines of different lengths drift "
            "against each other and meet again later: a closed hat on 7 against a 16-step kick lines up only every 112 steps. "
            "Lines stay locked to the song position, so looping or jumping in your DAW keeps everything in time. Drag LEN up/down, "
            "use the mouse wheel, or right-click it for a list (with Set all tracks)."))
st.append(table([["EACH LINE", "WHAT IT DOES"],
                 ["Pad name", "Click to hear it. Right-click: copy / paste / clear the line, or edit the pad in PAD VIEW."],
                 ["NOTE", "The MIDI note that plays this pad. Click to learn or pick one."],
                 ["M / S", "Mute / solo in the sequencer (DAW-automatable)."],
                 ["SW", "Lit: the line follows the pattern's SWING; off: straight."],
                 ["R", "Live roll: hold to repeat the pad at the ROLL rate, in time."],
                 ["LEN", "Line length, 1-32 steps."]],
                [1.2 * inch, 5.7 * inch]))
st.append(P("Header, patterns and song", "h2"))
st += bullets([
    "<b>INT / MIDI / BOTH</b>: what plays the pads while the DAW plays: the pattern, only your MIDI notes, or both (default).",
    "<b>TEMPO</b> for PLAY with the DAW stopped (or follow the DAW's tempo). <b>ROLL</b> rate, <b>SWING</b> 50-83%, <b>PLAY</b>, "
    "<b>REC</b> (records pads you play into the playing pattern), <b>CLEAR</b> (click twice).",
    "16 pattern slots, each with a trigger key (default notes 84-99): hold the key and that pattern plays in time. Put the keys in a MIDI clip to arrange.",
    "Right-click a slot to learn its key, copy / paste, clear, or save / load just that pattern. SAVE / LOAD store whole sets (" + mono(".wdpat") + ").",
    "Song mode: up to 64 entries (pattern, LOOP or END) in the strip at the bottom.",
    "Patterns are saved with your project; the Standalone also autosaves every couple of seconds.",
])

# ---- 11 kits ----------------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("11  Kits, patches and voices", "h1"))
st.append(P("A patch stores every sound setting: each pad's engine and controls, every CV routing, the Woggle Bug and LFO "
            "settings, and the output level. Click the LCD for the patch menu (or step with the arrows). <b>Save</b> overwrites "
            "your current patch, <b>Save As...</b> makes a new one, and you can delete it or open the patch folder. User patches "
            "are small " + mono(".wdpatch") + " files you can copy between computers. Pad layouts, MIDI mappings and "
            "patterns are not part of a patch. Your project remembers which patch was loaded and any unsaved changes."))
st.append(P("Every factory kit's pads are level-matched (each drum type at a set loudness), and the kits play at a similar overall "
            "loudness with peaks below the output protection."))
rows = [["KIT", "CHARACTER"], ["INIT", "The Groove Agent / General MIDI kit: every pad sounds like its GM drum (the defaults)."]]
rows += [[n, d] for n, d in KITS]
st.append(table(rows, [1.6 * inch, 5.3 * inch]))

st.append(P("Voice presets: one pad at a time", "h2"))
st.append(P("A <b>voice</b> is one pad's sound: its engine, every control and every CV routing on that pad. Loading a voice "
            "changes only that pad and keeps its <b>LEVEL</b> and <b>PAN</b>, so your mix stays as it is. Open the voice menu "
            "with the <b>VOICE PRESETS</b> button in PAD VIEW, by clicking a strip's name in RACK VIEW, or from "
            "<b>Voice presets...</b> in a pad's right-click menu."))
st.extend(bullets([
    "<b>Factory voices</b>: every pad of every factory kit (254 voices), sorted into KICKS, SNARES, CLAPS, SIDE STICKS, TOMS, "
    "HATS and CYMBALS and named after their kit (WOGGLE MACHINE // SNARE). The category for the pad you are editing is marked.",
    "<b>Save voice as...</b> stores the pad's voice under a name of your own; it then appears under YOUR VOICES. Your voices are "
    "small " + mono(".wdvoice") + " files in the Voices folder next to your patches (the menu can open it), so you can copy "
    "them between computers. <b>Delete</b> removes one.",
    "PAD VIEW shows the name of the voice last loaded on the pad (VOICE ...). Any pad can load any voice: a kick voice on a tom pad is fine.",
    "The browser edition keeps your voices in the browser and exports and imports the same " + mono(".wdvoice") + " files.",
]))

# ---- 12 MIDI ----------------------------------------------------------------------------------------------
st.append(PageBreak())
st.append(P("12  Pads, keyboards and MIDI learn", "h1"))
st.append(P("PAD LAYOUT... presets", "h2"))
st.append(table([["LAYOUT", "NOTES"],
                 ["General MIDI drum map (default)", "Pads on 36-51, plus other GM notes on the nearest pad (35 kick, 52-59 cymbals, "
                  "bongos/congas on the toms, claves and wood blocks on the side stick ...). Matches Groove Agent, DAW drum maps and GM files."],
                 ["Pads only: notes 36-51", "MPD18 and most 4x4 pad controllers."],
                 ["Keyboard: from C2 (48-63) / from middle C (60-75)", "16 keys in a row."]],
                [2.4 * inch, 4.5 * inch]))
st.append(P("MIDI learn", "h2"))
st.append(shot("learn_mode.png", "MIDI LEARN: every pad shows its note, every knob its controller.", width=5.6 * inch))
st += bullets([
    "Click <b>MIDI LEARN</b>: every pad and knob is outlined with its note (N 36) or controller (CC 21).",
    "Click a <b>pad</b>, then hit a key or pad on your controller: that note now plays it (taken from any pad that had it).",
    "Click a <b>knob</b>, then move a knob or fader on your controller: that CC now controls it.",
    "Right-click a pad or knob in learn mode to clear its mapping. Esc cancels / exits.",
    "Outside learn mode, right-click any knob -> Learn MIDI CC... / Clear MIDI CC, and right-click a pad -> Clear MIDI notes.",
    "Mappings are saved with the project. Note names use middle C = C3.",
])

# ---- 13 outputs ----------------------------------------------------------------------------------------
st.append(P("13  Outputs, CPU and tips", "h1"))
st += bullets([
    "<b>Multi-out:</b> besides the main stereo output there is one stereo output per pad, off until you switch it on in your "
    "DAW (Cubase: the Activate Outputs arrow next to the instrument in the VST Instruments rack). A pad on its own output plays only there; OUT still applies.",
    "<b>CPU:</b> a pad only computes while it sounds. Plaits' Particle, Modal and String are the heaviest engines. A full kit with a "
    "busy pattern uses a few percent of one core.",
    "<b>Velocity</b> scales each hit's level. Plaits and Braids keep their own character; Peaks' drums respond to the level only.",
    "<b>Long tails:</b> Plaits Modal / String ring by MORPH; Braids CYMB's length is AD DEC (it always plays through the AD envelope).",
    "<b>Tuned toms:</b> put Plaits Modal or Bass Drum on the tom pads and set FREQ to the notes of a scale (see MODAL GARDEN).",
])

# ---- 14 credits ----------------------------------------------------------------------------------------
st.append(P("14  Credits and licence", "h1"))
st.append(P("The sound engines are Mutable Instruments' Braids, Plaits and Peaks by Emilie Gillet, used unmodified under "
            "the MIT licence (github.com/pichenettes/eurorack). Thank you for sharing them. The Woggle Bug section is an original "
            "interpretation of the Wogglebug's control outputs (Wiard / Make Noise); Woggle Drum is not affiliated with Mutable "
            "Instruments, Make Noise or Wiard. Built with JUCE (AGPLv3)."))
st.append(P("Woggle Drum is free, open-source software under the GNU AGPL v3.0 or later. Source code: "
            "github.com/LexLongcoding/WoggleDrum. Its editor and sequencer come from Decu6000 and Dark Skies."))

doc.build(st)
print("wrote", OUT)
