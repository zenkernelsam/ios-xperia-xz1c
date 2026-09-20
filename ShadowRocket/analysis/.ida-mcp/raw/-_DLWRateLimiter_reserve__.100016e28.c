// -[DLWRateLimiter reserve:] @ 0x100016e28
double __cdecl -[DLWRateLimiter reserve:](DLWRateLimiter *self, SEL a2, unsigned __int64 a3)
{
  double v5; // d1
  unsigned __int64 v6; // d5
  double v7; // d2
  double result; // d0
  double v9; // d4
  double v10; // d2
  double v11; // d3
  double v12; // d3

  if ( !self->_limit )
    return 0.0;
  v5 = sub_100016DE0();
  v7 = v5 - self->_lastTime;
  result = 0.0;
  if ( v7 >= 0.0 )
    v9 = v5 - self->_lastTime;
  else
    v9 = 0.0;
  LODWORD(v7) = self->_limit;
  LODWORD(v6) = self->_burst;
  v10 = (double)*(unsigned __int64 *)&v7;
  v11 = self->_tokens + v9 * v10;
  if ( v11 > (double)v6 )
    v11 = (double)v6;
  v12 = v11 - (double)a3;
  self->_tokens = v12;
  self->_lastTime = v5;
  if ( v12 < 0.0 )
    return -v12 / v10;
  return result;
}
