I64 SumOfSquares(I64 *xs, I64 n)
{
  I64 i, sum = 0;
  for (i = 0; i < n; i++)
    sum += xs[i] * xs[i];
  return sum;
}
