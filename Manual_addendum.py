# Manual addendum (multithreading, Coulex warning), appended as the last page
# of Manual.pdf. Manual.pdf has no LaTeX source in this repository, so the
# addendum is typeset separately (reportlab) and appended:
#   python3 Manual_addendum.py /tmp/addendum.pdf
#   pdfunite <Manual.pdf without its last page> /tmp/addendum.pdf Manual.pdf
# (the original manual is the first 22 pages).
import sys
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import cm
from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
from reportlab.lib import colors
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, Table, TableStyle

ss = getSampleStyleSheet()
body = ParagraphStyle('b', parent=ss['BodyText'], fontName='Helvetica', fontSize=10, leading=13.5, spaceAfter=6)
h1 = ParagraphStyle('h1', parent=ss['Heading1'], fontName='Helvetica-Bold', fontSize=16, spaceAfter=10)
h2 = ParagraphStyle('h2', parent=ss['Heading2'], fontName='Helvetica-Bold', fontSize=12, spaceBefore=8, spaceAfter=6)
warnh = ParagraphStyle('wh', parent=body, fontName='Helvetica-Bold', fontSize=11, textColor=colors.HexColor('#a01010'), spaceAfter=4)
mono = lambda t: '<font face="Courier">%s</font>' % t

story = [
  Paragraph('Addendum (December 2026): multithreading in StopSim', h1),
  Paragraph('This addendum applies to the StopSim rewrite (branch <i>main</i>, Geant4 11.5 build). '
            'Where it differs from the sections before, this addendum applies.', body),
  Paragraph('A.1 Running StopSim on several threads', h2),
  Paragraph('StopSim built against Geant4 11.5 simulates on all hardware threads of the computer by default. '
            'The number of threads is set with ' + mono('/run/numberOfThreads N') + ' in the macro, before '
            + mono('/run/initialize') + '; in APCAD\'s StopSim form with the field <b>CPU threads</b> next to the '
            '<b>Run StopSim</b> button (0 = all threads). A StopSim built against Geant4 10.4 is single-threaded '
            'and ignores the command.', body),
  Paragraph('The output does not depend on the number of threads: every beam ion gets its random seed in a '
            'fixed order, and the traces are written in that order. When the run stops after a requested number '
            'of recorded reactions, the other threads may already have simulated a few more beam ions; these are '
            'not written, and the end-of-run report states how many were simulated in addition.', body),
  Spacer(1, 6),
]
warn = [
  Paragraph('WARNING - Coulomb excitation and multithreading', warnh),
  Paragraph('Coulomb excitation may interfere with multithreading. The cross sections are computed by the '
            'external programs CLX and DWEIKO, which exchange their input and output with StopSim through '
            'fixed file names in the working directory (' + mono('clx.dat') + ', ' + mono('clxout') + ', '
            + mono('clxdcy.dat') + ', ' + mono('dweiko.in') + ', ' + mono('dweiko.out') + ', '
            + mono('dweiko_inel.out') + '; with kinematics output also ' + mono('kine.dat') + '). Threads '
            'computing cross sections at the same time would overwrite each other\'s files. StopSim computes the '
            'tables one at a time and shares them between the threads, but this has <b>not been tested</b> with '
            'several threads.', body),
  Paragraph('Until it has been tested, run Coulomb-excitation simulations on <b>one thread</b> '
            '(' + mono('/run/numberOfThreads 1') + ', or CPU threads = 1 in APCAD), and do not run two '
            'Coulomb-excitation simulations in the same directory at the same time. StopSim prints a warning '
            '(StopSimCoulexMT) when Coulomb excitation runs on several threads, and APCAD asks for confirmation '
            'before starting such a run. Transfer reactions are not affected.', body),
]
t = Table([[warn]], colWidths=[16.5*cm])
t.setStyle(TableStyle([('BOX', (0,0), (-1,-1), 1.2, colors.HexColor('#a01010')),
                       ('BACKGROUND', (0,0), (-1,-1), colors.HexColor('#fff4f4')),
                       ('LEFTPADDING', (0,0), (-1,-1), 10), ('RIGHTPADDING', (0,0), (-1,-1), 10),
                       ('TOPPADDING', (0,0), (-1,-1), 8), ('BOTTOMPADDING', (0,0), (-1,-1), 6)]))
story.append(t)
doc = SimpleDocTemplate(sys.argv[1], pagesize=A4, leftMargin=2.25*cm, rightMargin=2.25*cm, topMargin=2.5*cm, bottomMargin=2.5*cm,
                        title='APCAD/StopSim manual - addendum: multithreading')
doc.build(story)
