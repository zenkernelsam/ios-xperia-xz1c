// -[DLWTailscaleSocket tickIdleAge] @ 0x100130efc
double __cdecl -[DLWTailscaleSocket tickIdleAge](DLWTailscaleSocket *self, SEL a2)
{
  double lastTickActivityTime; // d8
  double result; // d0

  lastTickActivityTime = self->_lastTickActivityTime;
  result = 0.0;
  if ( lastTickActivityTime > 0.0 )
    return fmax(CFAbsoluteTimeGetCurrent() - lastTickActivityTime, 0.0);
  return result;
}
