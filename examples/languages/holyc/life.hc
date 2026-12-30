// Conway's Life on a grid that C++ owns. The edges wrap.
I64 Neighbours(U8 *cells, I64 w, I64 h, I64 x, I64 y)
{
  I64 dx, dy, n = 0;
  for (dy = -1; dy <= 1; dy++)
    for (dx = -1; dx <= 1; dx++)
      if (dx || dy)
        n += cells[((y + dy + h) % h) * w + (x + dx + w) % w];
  return n;
}

// writes the next generation into `next` and returns how many cells live in it
I64 Step(U8 *cells, U8 *next, I64 w, I64 h)
{
  I64 x, y, n, alive = 0;
  for (y = 0; y < h; y++)
    for (x = 0; x < w; x++) {
      n = Neighbours(cells, w, h, x, y);
      next[y * w + x] = n == 3 || (n == 2 && cells[y * w + x]);
      alive += next[y * w + x];
    }
  return alive;
}

U0 Show(U8 *cells, I64 w, I64 h)
{
  I64 x, y;
  for (y = 0; y < h; y++) {
    for (x = 0; x < w; x++)
      if (cells[y * w + x]) "#"; else ".";
    "\n";
  }
}
