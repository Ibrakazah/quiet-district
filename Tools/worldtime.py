"""Небо и свет по часу: те же правила, что в Godot (world.gd, set_hour). Потом повторяются в C++."""
import math
def cl(x, a=0., b=1.): return max(a, min(b, x))
def ss(a, b, x): t = cl((x - a) / (b - a)); return t * t * (3 - 2 * t)
def lp(a, b, t): return a + (b - a) * t
def l3(a, b, t): return [lp(x, y, t) for x, y in zip(a, b)]
def look(hour, storm):
    u = (hour - 6) / 14.5; el = math.sin(u * math.pi) * 40 if 0 <= u <= 1 else -14.; az = lp(-70, 115, cl(u)); day = ss(-1, 12, el); gold = (1 - ss(5, 32, el)) * ss(-2, 4, el); night = 1 - day; k = ss(0, .8, storm) if storm > 0 else 0.
    e = 4.2 * ss(0, 12, el) * (1 - gold * .15) * (1 - k * .93); col = l3((1, .91, .76), (1, .72, .47), gold); p, a = math.radians(max(el, .6)), math.radians(az)
    sun = [math.sin(a) * math.cos(p), math.sin(p), math.cos(a) * math.cos(p)]
    top = l3(l3((.07, .42, .80), (.13, .33, .66), gold), (.004, .007, .016), night); hor = l3(l3((.85, 1, 1.1), (.86, .78, .72), gold), (.03, .043, .072), night)
    lit = l3(l3((1.9, 1.85, 1.72), (1.5, 1.12, .88), gold), (.05, .062, .095), night); dark = l3(l3((.82, .95, 1), (.5, .45, .4), gold), (.007, .009, .015), night); dk = l3((.2, .23, .26), (.004, .006, .011), night); v = max(hor)
    fog = [x * .8 for x in l3(hor, (v, v, v), .25)]; fd = lp(.0016, .007, night)
    if k > .5: lit, dark = l3((.34, .37, .4), (.036, .044, .062), night), dk
    if k > 0: fog = l3(fog, [x * 1.6 for x in dk], k); fd = lp(fd, .0085, k)
    g = [(.35 + gold) * day * x for x in (1, .6, .3)]
    return dict(mpc=dict(world0=sun + [day], world1=[.25, 1, night, 0], player=[0, 0, 68, 0], top=top + [ss(.6, 1, night)], horizon=hor + [ss(.7, 1, night) * (1 - k)], glow=g + [lp(.36, 1.05, k)], sunc=[x for x in col] + [e], cloud_lit=lit + [0], cloud_dark=dark + [0]),
        sun=dict(pitch=-max(el, .6), yaw=-90 - az, lux=e * math.pi, color=col), moon=dict(lux=0 if e > .01 else .16 * ss(.6, 1, night) * math.pi * (1 - k * .55), color=(.55, .7, 1)), fog=dict(color=[x * lp(.8, .6, night) for x in fog], density=fd), exposure=lp(1.2, 1.7, night))
if __name__ == '__main__': print(look(15.5, 0)); print(look(23, .5))
