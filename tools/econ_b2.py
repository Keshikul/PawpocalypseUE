"""econ_b2 - the levers of the playtest of 2026-12-13 (its worklist's B2; the review: docs/ECONOMY-REVIEW-2026-12-13.md) for econ_review.

Every lever is applied IN MEMORY: Data/ is never written. econ_review.apply() hands a lever it does not know to
apply_b2() here. The rules (B2.2):
  nocaps            no shop line has a cap. The lines with a natural ceiling (ASYM: a chance or a share that cannot pass
                    100 %) add a share of WHAT IS LEFT each level: effect(L) = 1 - (1 - step)^L, never 1. The others are
                    what their data says with the cap gone (multiplicative: step^L; additive: step x L).
  biomes            (designer's answer 8) a biome once opened stays open through every Reawaken, and biomes open ONE AT A
                    TIME: biome n's Catnip goal counts the Catnip earned since biome n-1 opened (a boss biome: since its
                    boss fell too), not the run's whole Catnip (today a boss opens three at once).
  legacycat         Legacy keeps Catnip only: no free shop levels, no starting biome.
  frac              Catnip is banked in fractions: no rounding of each kill to a whole Catnip (today a Backyard mouse
                    worth 0.33 pays 1).
  exec / execboss<f> Execute in the model at all (pawsim had none): an enemy dies at the threshold, so it has (1 - t) of
                    its HP; execboss<f>: a boss too, at f times the threshold.
and the numbers (B2.3):
  rea.<field>=<v>           a ReawakenConstantsData number (reawaken_mult_exponent, reawaken_mult_scale ...)
  ehp<R>                    each biome's enemies R times the HP (and reward: rewards stay 0.0433 x HP) of the biome
                            before it, from biome 2 on (today about 3.9); the Backyard's stay. ehp<R>@<k>: from biome k.
  ehp.<n>=*<f>              biome n's own enemies times f (HP and reward)
  reward*<f>                every enemy's reward times f
  bosshp.<n>=<v>            that biome's boss HP (hp<n>x<f> in econ_review multiplies)
  cost*<f>                  every shop line's base cost times f
"""
from __future__ import annotations

import math

# Shop lines whose effect is a chance or a share: they cannot pass 100 %.
ASYM = ("crit_chance", "execute", "overkill", "pounce_cooldown", "shield_pierce")

_B2 = {"exec": False, "execboss": 0.0}


def _nocaps(g, P):
    for uid, u in g.upgrades.items():
        u.cap = -1.0
        u.cap_per_floor = 0.0
        u.cap_per_reawaken = 0.0
        if uid in ASYM:
            u.asym = True


def _biomes(P):
    """Biomes open ONE AT A TIME, each on the Catnip earned since the one before it opened (a set on the State); a
    Reawaken locks them again but Legacy's starting biome. The stage and boss gates are today's."""

    def unlocked_tiers(self):
        d = self.__dict__
        opened = d.setdefault("_b2_open", {1})
        since = d.setdefault("_b2_since", {})  # biome n -> lifetime Catnip when it became the NEXT one to open
        stage = self.evolution_stage()
        for t in self.g.tiers:
            n = t.index
            if n in opened:
                continue
            if (n - 1) not in opened:
                break
            if t.required_evolution_stage > stage or not self.bosses_cleared_for_stage(t.required_evolution_stage):
                break
            mark = since.setdefault(n, self.lifetime_catnip_ever)
            if self.lifetime_catnip_ever - mark >= t.catnip_to_unlock:
                opened.add(n)
                continue
            break
        return [t for t in self.g.tiers if t.index in opened]

    orig_reawaken = P.State.reawaken

    def reawaken(self):
        # Revised 2026-12-14 (the designer): the biomes lock again with the run; Legacy's starting biome and every biome
        # before it is open, and the count toward the next starts over.
        out = orig_reawaken(self)
        self.__dict__["_b2_open"] = set(range(1, max(int(self.starting_biome_index()), 1) + 1))
        self.__dict__["_b2_since"] = {}
        return out

    P.State.unlocked_tiers = unlocked_tiers
    P.State.reawaken = reawaken


def _execute(P):
    orig_kill = P.State.kill_rate_per_sec
    orig_util = P.State.utility
    orig_eff = P.boss_effective_hp

    def theta(self):
        u = self.g.upgrades["execute"]
        return min(max(u.clamped(self.upgrade_levels.get("execute", 0), self.floors_reached(), self.reawaken_count), 0.0), 0.95)

    def kill_rate_per_sec(self, tier, aura_on_boss=False):
        _LAST[0] = self
        if not _B2["exec"]:
            return orig_kill(self, tier, aura_on_boss)
        dps = self.kitten_count() * self.kitten_dps_each() if aura_on_boss else self.total_dps()
        return min(dps / (tier.avg_hp * (1.0 - theta(self))), self.spawn_rate_per_sec(tier) * self.coverage(tier))

    def utility(self, tier):
        v = orig_util(self, tier)
        f = _B2["execboss"]
        if f > 0.0:
            v /= math.sqrt(1.0 - f * theta(self))  # the damage term sees what Execute is worth on a boss
        return v

    def boss_effective_hp(tier, scale=1.0, pierce=0.0):
        v = orig_eff(tier, scale, pierce)
        f = _B2["execboss"]
        st = P_STATE[0]() or _LAST[0]   # plain pawsim has no review to hand the state over: the last one asked
        if f > 0.0 and st is not None:
            v *= 1.0 - f * theta(st)
        return v

    P.State.kill_rate_per_sec = kill_rate_per_sec
    P.State.utility = utility
    P.boss_effective_hp = boss_effective_hp


# The field's own ceiling on kills a second, whatever spawns (measured 2026-12-14 in PawCore's field, a cat that kills
# with one blow, 320 enemies alive, 40 s each; docs/ECONOMY-REVIEW-2026-12-13.md section 10): the paw strikes one enemy a
# blow (2.0 a second at Attack Speed level 0: measured 2.0), the aura sweeps about 15 a second at its first radius, and a
# kitten kills about 4.5 a second for each x1 of Kitten Speed (10 kittens at x2.1: ~150 with the rest; 30 at x14: ~1500).
# Between biomes the same build measured 60 to 160: read these as within a factor of 2.
KILLS_PER_AURA = 15.0
KILLS_PER_KITTEN = 4.5
_CEIL = {"on": True}


def kill_ceiling(self) -> float:
    g = self.g
    fl, rw = self.floors_reached(), self.reawaken_count
    lv = self.upgrade_levels
    paw = float(g.combat.get("base_attack_speed", 2.0)) * g.upgrades["attack_speed"].clamped(lv.get("attack_speed", 0), fl, rw)
    aura = 0.0
    if self.aura_owned():
        aura = KILLS_PER_AURA * g.upgrades["aura_radius"].clamped(lv.get("aura_radius", 0), fl, rw)
    kit = KILLS_PER_KITTEN * self.kitten_count() * g.upgrades["kitten_speed"].clamped(lv.get("kitten_speed", 0), fl, rw)
    return paw + aura + kit


def _ceiling(P):
    orig = P.State.kill_rate_per_sec

    def kill_rate_per_sec(self, tier, aura_on_boss=False):
        v = orig(self, tier, aura_on_boss)
        return min(v, kill_ceiling(self)) if _CEIL["on"] and not aura_on_boss else v

    P.State.kill_rate_per_sec = kill_rate_per_sec


P_STATE = [lambda: None]
_LAST = [None]
_installed = set()


def install_d46(P, boss_share) -> None:
    """The rules of CodeConstants d46_rules in the model (pawsim's load_game_data_csv calls this when the data has them
    on): the game's own are PcEconomy AdvanceOpenBiomes / KillCatnip and PcField Hit / BossTakeDamage."""
    if "d46" in _installed:
        return
    _installed.add("d46")
    _biomes(P)
    P.whole_catnip = lambda amount: max(amount, 0.0)
    if "exec" not in _installed:
        _execute(P)
        _installed.add("exec")
    _B2["exec"] = True
    _B2["execboss"] = float(boss_share)
    _ceiling(P)


def _rebase(g, P):
    """econ_review's WaveTier keeps the biome's base HP from load: read it again after the enemies changed."""
    for t in g.tiers:
        if hasattr(t, "_base_hp"):
            t._base_hp = P.Tier.avg_hp.fget(t)


def _home(e):
    """An enemy's own biome, from its id's prefix (the pools also hold the next biome's common)."""
    return e.id.split("_")[0]


def _scale_enemies(g, P, factor_of_tier):
    prefix = {}
    for t in g.tiers:
        own = max((ew for ew in t.__dict__.get("pool", []) or []), key=lambda ew: ew[1], default=None)
        ladder = t.__dict__.get("_ladder")
        if ladder:
            own = max(((e, w) for e, w, _a, _f in ladder), key=lambda ew: ew[1])
        if own:
            prefix[_home(own[0])] = t.index
    seen = set()
    for t in g.tiers:
        es = [e for e, _w in (t.__dict__.get("pool") or [])]
        es += [row[0] for row in (t.__dict__.get("_ladder") or [])]
        if t.golden is not None:
            es.append(t.golden)
        for e in es:
            if id(e) in seen:
                continue
            seen.add(id(e))
            f = factor_of_tier(prefix.get(_home(e), t.index))
            e.hp *= f
            e.reward_catnip *= f
    _rebase(g, P)


def apply_b2(lever, g, P, state_getter) -> bool:
    P_STATE[0] = state_getter
    if lever == "nocaps":
        _nocaps(g, P)
    elif lever == "biomes":
        _biomes(P)
    elif lever == "frac":
        P.whole_catnip = lambda amount: max(amount, 0.0)
    elif lever == "exec" or lever.startswith("execboss"):
        if "exec" not in _installed:
            _execute(P)
            _installed.add("exec")
        _B2["exec"] = True
        if lever.startswith("execboss"):
            _B2["execboss"] = float(lever[8:] or 1.0)
    elif lever == "noceil":
        _CEIL["on"] = False  # the model before 2026-12-14: no ceiling on kills a second
    elif lever.startswith("combat."):
        field, value = lever[len("combat."):].split("=")
        g.combat[field] = float(value)
    elif lever == "legacycat":
        # Legacy keeps Catnip only: no free shop levels (with the caps gone its 26 free levels of every line would be
        # worth more than a whole game's Catnip) and no starting biome (biomes stay open).
        g.branches["legacy"].extra_effects = {k: [0.0] * len(v) for k, v in g.branches["legacy"].extra_effects.items()} \
            if hasattr(g.branches["legacy"], "extra_effects") else {}
        P.State.starting_upgrade_level = lambda self: 0
    elif lever.startswith("rea."):
        k, v = lever[4:].split("=")
        if k not in g.reawaken:
            raise SystemExit(f"rea.{k}: no such Reawaken constant")
        g.reawaken[k] = float(v)
    elif lever.startswith("ehp."):
        n, v = lever[4:].split("=")
        f = float(v.lstrip("*"))
        _scale_enemies(g, P, lambda i: f if i == int(n) else 1.0)
    elif lever.startswith("ehp"):
        body = lever[3:]
        r, k = (body.split("@") + ["2"])[:2]
        r, k = float(r), int(k)
        commons = {}
        for t in g.tiers:
            rows = t.__dict__.get("_ladder") or [(e, w, 0, 0) for e, w in (t.__dict__.get("pool") or [])]
            commons[t.index] = max(rows, key=lambda row: row[1])[0].hp
        target = dict(commons)
        for n in sorted(commons):
            if n >= k:
                target[n] = target[n - 1] * r
        _scale_enemies(g, P, lambda i: target[i] / commons[i])
    elif lever.startswith("reward*"):
        f = float(lever[7:])
        for t in g.tiers:
            t.reward_multiplier = t.reward_multiplier * f if not hasattr(t, "_base_rm") else t.reward_multiplier
            if hasattr(t, "_base_rm"):
                t._base_rm *= f
    elif lever.startswith("bosshp."):
        n, v = lever[7:].split("=")
        g.tiers[int(n) - 1].boss["total_hp"] = float(v)
    elif lever.startswith("cost*"):
        f = float(lever[5:])
        for u in g.upgrades.values():
            u.base_cost *= f
    else:
        return False
    return True
