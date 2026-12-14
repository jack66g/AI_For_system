# The ink of the text of one row of the file list in a screenshot: the
# darkest pixel and how many pixels are darker than a limit, in the strip
# where the name is drawn. To compare one row between screenshots.
# usage: row_ink.py <png> <y centre> [<y centre>...]
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
import shot_png

path = sys.argv[1]
_width, _height, rows = shot_png.load(path)
for y in sys.argv[2:]:
    y = int(y)
    darkest, count, total = 255, 0, 0
    for yy in range(y - 9, y + 10):
        row = rows[yy]
        for x in range(288, 440):
            r, g, b = row[x * 4], row[x * 4 + 1], row[x * 4 + 2]
            lum = (r * 299 + g * 587 + b * 114) // 1000
            darkest = min(darkest, lum)
            total += 1
            if lum < 110:
                count += 1
    print('%-28s y=%d  darkest %3d  ink pixels %d of %d' % (os.path.basename(path), y, darkest, count, total))
