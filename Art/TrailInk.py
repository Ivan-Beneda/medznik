"""Send resampled centrelines to Topograph.cjs over stdin."""
import json
from Camp import TRAILS, curve


def lines():
    for width, knots in TRAILS:
        points = curve(knots)
        yield width, points[::4].round(4).tolist()+[points[-1].round(4).tolist()]


if __name__ == '__main__':
    print(json.dumps(list(lines()), separators=(',', ':')))
