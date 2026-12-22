# Autopilot source. Python syntax, compiled to Flash (AVM1) bytecode by build_autoplay.py.
# Names assigned in a function are locals; persistent state lives on _root.aw.
# It only does what the buttons do: same prices, same training times, same limits.

def aw_text(s):
    if _root.aw.last != s:
        _root.aw.last = s
        _root.aw_lbl.text = s
        _root.aw_lbl.setTextFormat(_root.aw.fmt)

def aw_buy(id):
    _root.menu.add_to_tray(id)

def aw_turret(spot, id):
    if _root.cash >= _root.TU[id][1]:
        _root.create_turret(spot, id, 1)

def aw_spot():
    price = 1000
    if _root.addons == 1:
        price = 3000
    if _root.addons < 2 and _root.cash >= price:
        _root.cash = _root.cash - price
        _root.addons = _root.addons + 1

def aw_evolve():
    t = _root.tech_level
    if t < 5 and _root.xp >= _root.EV[t - 1]:
        _root.tech_level = t + 1
        base = _root.game.ennemies.ennemybase1
        base.max_health = base.max_health + 300 * (t + 1)
        base.health = base.health + 300 * (t + 1)

def aw_special():
    c = _root.menu.getInstanceAtDepth(-16366)
    n = "special" + _root.tech_level
    _root.game.attachMovie(n, n, 99999)
    c.timer = 0

def aw_reset():
    a = _root.aw
    a.playing = True
    a.phase = 0
    a.cd = 40
    a.ip = 0
    a.live = 0
    a.hold = 0
    a.train = False
    a.saving = False

def aw_tap(a):
    # one tap: freeze a few frames, which resets every unit's attack swing
    a.live = a.live + 1
    if a.live >= 7:
        a.live = 0
        a.hold = 6
        a.taps = a.taps + 1
        _root.PAUSED = True

def aw_tick():
    a = _root.aw
    # A toggles the autopilot
    if Key.isDown(65):
        if not a.keyA:
            a.keyA = True
            a.on = not a.on
            a.train = False
            a.hold = 0
            if _root._currentframe == 13 and not a.user:
                _root.PAUSED = False
    else:
        a.keyA = False
    if _root._currentframe != 13:
        a.playing = False
        a.user = False
        aw_text("AUTOPILOT loaded - press Play and pick a difficulty")
        return
    if not a.playing:
        aw_reset()
    if not a.on:
        aw_text("AUTOPILOT OFF - press A to turn on")
        return
    # Space stays a normal pause key
    if Key.isDown(32):
        if not a.keyS:
            a.keyS = True
            a.user = not a.user
            if not a.user:
                _root.PAUSED = False
                a.train = False
                a.hold = 0
    else:
        a.keyS = False
    _root.pause._visible = a.user
    _root.menu._visible = not a.user
    if a.user:
        _root.PAUSED = True
        return
    tray = _root.menu.tray
    if a.train:
        # training continues while paused: wait for the queue to empty
        if tray[0] == 0:
            a.train = False
            _root.PAUSED = False
        else:
            _root.PAUSED = True
            aw_text("AUTOPILOT - paused while the queue trains")
        return
    if a.hold > 0:
        a.hold = a.hold - 1
        if a.hold > 0:
            _root.PAUSED = True
            return
    _root.PAUSED = False

    # look at the field
    list = _root.ennemies
    n = list.length
    T = _root.tech_level
    E = _root.etech_level
    cash = _root.cash
    clock = _root.game.base_comp.tech_timer
    edge = 700
    if T == 4:
        edge = 800
    if T == 5:
        edge = 730
    me = 0
    ne = 0
    inw = 0
    near = 9999
    front = 0
    ntype = 0
    i = 2
    while i < n:
        u = list[i]
        x = _root.game.ennemies["ennemy" + u[0]]._x
        if x > 0:
            if u[2] == 2:
                ne = ne + 1
                if x > 190 and x < edge:
                    inw = inw + 1
                if x < near:
                    near = x
                    ntype = u[1]
            else:
                me = me + 1
                if x > front:
                    front = x
        i = i + 1
    q = 0
    i = 0
    while i < 5:
        if tray[i] != 0:
            q = q + 1
        i = i + 1
    ready = _root.menu.getInstanceAtDepth(-16366).timer == 2000
    if a.cd > 0:
        a.cd = a.cd - 1
    act = a.cd == 0

    if a.phase == 0 and act and _root.xp >= 45000:
        if cash >= 25000 or E > 4 or (E == 4 and clock >= 3000):
            a.phase = 1

    if a.phase == 0:
        # STONE AGE WALL
        tapping = ne > 0 and near < 240 and me + q <= 3
        if tapping:
            aw_tap(a)
            aw_text("AUTOPILOT 1/3 Stone Age wall - tapping pause to save the base")
        else:
            a.live = 0
            aw_text("AUTOPILOT 1/3 Stone Age wall - " + int(_root.xp) + " / 45000 XP, $" + int(cash) + " / 25000")
        if not act:
            return
        if ready and (inw >= 5 or (ne > 0 and near < 230 and inw >= 2)):
            aw_special()
            a.cd = 15
            return
        if _root.spot1_turret == 0 and cash >= 200:
            aw_turret(1, 2)
            a.cd = 80
            return
        if _root.addons == 0 and cash >= 1200:
            aw_spot()
            a.cd = 20
            return
        if _root.addons > 0 and _root.spot2_turret == 0 and cash >= 200:
            aw_turret(2, 2)
            a.cd = 80
            return
        cap = 20
        if E == 1:
            cap = 6
        if E == 2:
            cap = 12
        if E == 3:
            cap = 16
        unit = 2 - a.ip % 2
        price = _root.EN[unit][1]
        if ne > 0 and near < 750 and me + q < cap and q < 5 and cash >= price:
            if _root.spot1_turret != 0 or near < 330 or cash >= 200 + price:
                aw_buy(unit)
                a.ip = a.ip + 1
                a.cd = 10
        return

    if T < 4:
        aw_text("AUTOPILOT 2/3 Jumping to the Modern age")
        if act:
            aw_evolve()
            a.cd = 25
        return

    # ATTACK
    unit = 11
    if T == 5:
        unit = 14
    price = _root.EN[unit][1]
    contact = ne > 0 and near < 240
    if me > 0:
        if front > 640 or (ne > 0 and near - front < 230):
            contact = True
    refill = me <= 12 and (cash >= price * 3 or q == 5 or (q > 0 and cash >= price))
    if refill and act and (q == 5 or (q > 0 and cash < price)):
        a.train = True
        a.cd = 12
        return
    if contact and not refill and (ntype != 11 or me < 4 or ne == 0):
        aw_tap(a)
        aw_text("AUTOPILOT 3/3 Attack - tapping pause so heavy units never land a hit")
    else:
        a.live = 0
        aw_text("AUTOPILOT 3/3 Attack - " + me + " soldiers, $" + int(cash))
    if not act:
        return
    if T == 4 and E == 5 and _root.xp >= 200000 and cash >= 15000:
        aw_evolve()
        a.cd = 25
        return
    if ready and inw >= 2:
        aw_special()
        a.cd = 15
        return
    if not contact and q > 0 and (q == 5 or cash < price):
        a.train = True
        a.cd = 25
        return
    if q < 5 and (refill or not contact):
        need = price
        if a.saving:
            need = price * 3
        if cash >= need:
            a.saving = False
            aw_buy(unit)
            a.cd = 10
        else:
            a.saving = True
            if me == 0 and near < 430 and cash >= _root.EN[unit - 1][1]:
                aw_buy(unit - 1)
                a.cd = 10
