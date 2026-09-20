// -[DLWGroupTesterResult scoreForOnce] @ 0x10016354c
double __cdecl -[DLWGroupTesterResult scoreForOnce](DLWGroupTesterResult *self, SEL a2)
{
  double tcpTime; // d0
  double ttfbTime; // d8
  double totalTime; // d9
  double v5; // d1
  bool v6; // nf
  double v7; // d0
  double v8; // d12
  double v9; // d0
  double v10; // d8
  double v11; // d0
  double result; // d0

  tcpTime = self->_tcpTime;
  ttfbTime = self->_ttfbTime;
  totalTime = self->_totalTime;
  v5 = tcpTime / -300.0;
  v6 = tcpTime < 1.0;
  v7 = -0.00333333333;
  if ( !v6 )
    v7 = v5;
  v8 = exp(v7) * 100.0;
  v9 = ttfbTime / -500.0;
  if ( ttfbTime < 1.0 )
    v9 = -0.002;
  v10 = exp(v9) * 100.0;
  v11 = totalTime / -800.0;
  if ( totalTime < 1.0 )
    v11 = -0.00125;
  result = fmin(v10 * 0.4 + v8 * 0.4 + exp(v11) * 100.0 * 0.2, 100.0);
  if ( result < 0.0 )
    return 0.0;
  return result;
}
