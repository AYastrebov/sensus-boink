/* SPDX-License-Identifier: MIT
 * host/springs.h on the PC: prints one line for each thing that is wrong, and nothing if all is well. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../host/springs.h"

static float energy(const Pair *p)           /* the largest way or speed of any spring */
{
  float most = 0;
  for (int i = 0; i < 2; i++) for (int k = 0; k < 8; k++) {
    const Spring *s = (const Spring *)&p->body[i] + k;
    if (!isfinite(s->at) || !isfinite(s->speed)) return INFINITY;
    most = fmaxf(most, fmaxf(fabsf(s->at), fabsf(s->speed)));
  }
  return most;
}
static void run(Pair *p, float seconds) { for (int n = (int)(seconds * 1000 / STEP_MS); n > 0; n--) pair_step(p); }
#define WRONG(...) (printf(__VA_ARGS__), putchar('\n'))

int main(void)
{
  Pair p;
  pair_start(&p);
  run(&p, 2);
  if (p.boinks < 1 || p.boinks > 8) WRONG("%d boinks in the first two seconds", p.boinks);
  run(&p, 13);
  if (energy(&p) > 0.01f) WRONG("not at rest after 15 s: %f", energy(&p));
  int before = p.boinks;
  run(&p, 5);
  if (p.boinks != before) WRONG("they boink at rest");

  for (int i = 0; i < 2; i++) {              /* each dragged into the other: that one gives way; away: it does not */
    float in = i ? -0.58f : 0.58f;
    pair_start(&p); run(&p, 15); before = p.boinks;
    p.held = i; p.body[i].lean_x.target = in;
    run(&p, 1.5f);
    if (p.boinks == before) WRONG("body %d dragged in does not boink", i);
    if (p.boinks > before + 5) WRONG("body %d held against the other chatters: %d", i, p.boinks - before);
    before = p.boinks;
    run(&p, 6);
    float other = p.body[!i].lean_x.at * (i ? -1 : 1);
    if (other < 0.05f) WRONG("body %d does not push the other: %f", i, other);
    if (p.boinks != before || energy(&p) > 0.65f) WRONG("body %d held against the other does not come to rest: %d, %f", i, p.boinks - before, energy(&p));
    p.body[i].lean_x.target = -in;
    run(&p, 3);
    if (fabsf(p.body[!i].lean_x.at) > 0.02f) WRONG("body %d dragged away takes the other along", i);
    before = p.boinks;
    pair_release(&p);
    run(&p, 1);
    if (p.boinks == before) WRONG("body %d let go from afar does not swing into the other", i);
  }

  srand(1);                                  /* a wild finger never blows it up */
  pair_start(&p);
  for (int n = 0; n < 20000; n++) {
    if (n % 40 == 0) {
      pair_release(&p);
      p.held = rand() % 3 - 1;
      if (p.held >= 0) {
        Body *b = &p.body[p.held];
        b->lean_x.target = (rand() % 117 - 58) * 0.01f;
        b->stretch.target = (rand() % 53 - 26) * 0.01f;
        b->lean_z.speed -= 0.9f; b->poke.speed = 1.5f;
      }
    }
    pair_step(&p);
    if (!(energy(&p) < 60)) { WRONG("it blows up at step %d: %f", n, energy(&p)); break; }
  }
  pair_release(&p); run(&p, 15);
  if (!(energy(&p) < 0.01f)) WRONG("not at rest after the wild finger: %f", energy(&p));
  return 0;
}
