// -[DLWTailscaleSocket noteTickActivity] @ 0x100130cdc
void __cdecl -[DLWTailscaleSocket noteTickActivity](DLWTailscaleSocket *self, SEL a2)
{
  if ( -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling") )
  {
    self->_lastTickActivityTime = CFAbsoluteTimeGetCurrent();
    -[DLWTailscaleSocket updateControlWatchdogTimer](self, "updateControlWatchdogTimer");
  }
}
