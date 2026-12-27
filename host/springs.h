/* SPDX-License-Identifier: MIT
 * The physics of the pair: nothing here knows of the unit, so tests/springs.c runs it on the PC.
 * Two panels attach to a dress form at y = 0. Each is a handful of damped springs (Jelly's), and
 * where they would overlap a stiff, damped contact pushes them apart: that is the boink.
 * Units: a panel is 0.65 in radius and 1.1 deep.
 */
#pragma once

/* One damped spring. */
typedef struct { float at, speed, target; } Spring;
typedef struct {
  Spring lean_x, lean_z;                     /* the whole body bends */
  Spring wave_x, wave_z;                     /* second bending mode: the top swings against the middle */
  Spring stretch, bulge, twist, poke;
} Body;
typedef struct {
  Body body[2];                              /* left, right */
  int held;                                  /* the one under the finger, -1: none */
  int apart;                                 /* steps since they last touched */
  int boinks;
  float hit;                                 /* how fast they met, the last time */
} Pair;

#define BESIDE 0.69f                         /* the feet stand at x = -BESIDE and BESIDE; tools/gen_mesh.py has it too */
enum { STEP_MS = 4, CONTACTS = 4 };

/* hz: how fast it swings by itself; damping: 1 would stop it without a swing. */
static float spring(Spring *s, float hz, float damping, float push, float limit)
{
  const float dt = 0.001f * STEP_MS;
  float w = 6.2832f * hz;
  float a = (s->target - s->at) * w * w - 2.0f * damping * w * s->speed + push;
  s->speed += a * dt;
  s->at += s->speed * dt;
  if (s->at > limit) { s->at = limit; if (s->speed > 0) s->speed = 0; }
  if (s->at < -limit) { s->at = -limit; if (s->speed < 0) s->speed = 0; }
  return a;
}

/* How much wider than at rest, near the middle: the volume stays. As bend() in shaders.h, to the first order. */
static float wider(const Body *b) { return b->bulge.at - 0.5f * b->stretch.at; }

/* Sideways force on the modes of the right body; the left one gets the opposite. */
static void contact(Pair *p, float *lean, float *wave, float *squeeze)
{
  /* depth fraction, panel radius there, so that they are seen to touch, and the two bending modes of bend() */
  static const float at[CONTACTS][4] = {
    { 0.30f, 0.596f, 0.1215f, 0.1746f }, { 0.50f, 0.650f, 0.3125f, 0.2750f },
    { 0.70f, 0.596f, 0.5635f, 0.1274f }, { 0.85f, 0.464f, 0.7772f, -0.2673f } };
  const Body *l = &p->body[0], *r = &p->body[1];
  float widths = wider(l) + wider(r), closing_most = 0.0f, dz = l->lean_z.at - r->lean_z.at;
  int i, touching = 0;
  *lean = *wave = *squeeze = 0.0f;
  for (i = 0; i < CONTACTS; i++) {
    const float radius = at[i][1], first = at[i][2], second = at[i][3];
    float side = dz * first;                 /* one leans to you, the other away: round bodies miss a little */
    float deep = radius * (2.0f + widths) - 2.0f * BESIDE - side * side / (4.0f * radius)
               + (l->lean_x.at - r->lean_x.at) * first + (l->wave_x.at - r->wave_x.at) * second;
    float closing = (l->lean_x.speed - r->lean_x.speed) * first + (l->wave_x.speed - r->wave_x.speed) * second;
    float force;
    if (deep <= 0.0f) continue;
    touching = 1;
    if (closing > closing_most) closing_most = closing;
    force = 1300.0f * deep + 9.0f * closing;
    if (force < 0.0f) continue;              /* they do not stick */
    *lean += force * first;
    *wave += force * second;
    *squeeze += force;
  }
  if (!touching) { if (p->apart < 1000) p->apart++; return; }
  if (p->apart >= 15 && closing_most > 0.60f) {     /* a hit, not a tremble while they rest against each other */
    p->boinks++;
    p->hit = closing_most;
    for (i = 0; i < 2; i++) {
      p->body[i].stretch.speed += 0.45f * closing_most;     /* squeezed at the side, it goes up */
      p->body[i].twist.speed += (i ? -0.5f : 0.5f) * closing_most;
    }
  }
  p->apart = 0;
}

/* STEP_MS of time. Equal steps, so that it wobbles alike at any frame rate. */
static void pair_step(Pair *p)
{
  float lean, wave, squeeze;
  int i;
  contact(p, &lean, &wave, &squeeze);
  for (i = 0; i < 2; i++) {
    Body *b = &p->body[i];
    int held = p->held == i;
    float hold = held ? 0.45f : p->apart < 5 ? 0.22f : 0.075f, way = i ? 1.0f : -1.0f;
    /* damped while they touch: held against each other, they must come to rest */
    /* no two alike, or both would dance in step */
    float own = i ? 1.07f : 1.0f;
    float ax = spring(&b->lean_x, held ? 3.2f : 2.1f * own, hold, way * lean, 0.62f);
    float az = spring(&b->lean_z, held ? 3.2f : 2.25f * own, hold, 0.0f, 0.40f);
    float as = spring(&b->stretch, 3.7f * own, held ? 0.40f : 0.085f, 0.0f, 0.34f);
    /* The upper half is late whenever the body changes its speed. */
    spring(&b->wave_x, 5.9f * own, 0.07f, ax * 0.42f + way * wave * 0.3f, 0.13f);
    spring(&b->wave_z, 6.1f * own, 0.07f, az * 0.42f, 0.13f);
    spring(&b->bulge, 5.2f * own, p->apart < 5 ? 0.25f : 0.08f, as * -0.30f + squeeze * 0.10f, 0.12f);
    spring(&b->twist, 3.3f * own, 0.08f, 0.0f, 0.45f);
    spring(&b->poke, 4.6f, held ? 0.50f : 0.16f, 0.0f, 0.34f);
  }
}

static void pair_release(Pair *p)
{
  int i;
  for (i = 0; i < 2; i++) {
    Body *b = &p->body[i];
    b->lean_x.target = b->lean_z.target = b->stretch.target = b->twist.target = b->poke.target = 0.0f;
  }
  p->held = -1;
}

/* As if just put down, and swung together: the first thing to see is a boink. */
static void pair_start(Pair *p)
{
  static const Pair still = { .held = -1, .apart = 1000 };
  *p = still;
  p->body[0].lean_x.speed = -5.5f; p->body[1].lean_x.speed = 5.0f;
  p->body[0].lean_z.speed = -0.8f; p->body[1].lean_z.speed = -1.1f;
  p->body[0].stretch.speed = -2.2f; p->body[1].stretch.speed = -1.8f;
}
