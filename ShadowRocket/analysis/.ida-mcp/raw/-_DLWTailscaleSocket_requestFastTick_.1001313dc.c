// -[DLWTailscaleSocket requestFastTick] @ 0x1001313dc
void __cdecl -[DLWTailscaleSocket requestFastTick](DLWTailscaleSocket *self, SEL a2)
{
  -[DLWTailscaleSocket noteTickActivity](self, "noteTickActivity");
  -[DLWTailscaleSocket resumeDeferredControlReconnectIfNeeded](self, "resumeDeferredControlReconnectIfNeeded");
  if ( !self->_tickFastMode || self->_tickTimerParked )
    -[DLWTailscaleSocket scheduleTickTimerFast:immediate:](self, "scheduleTickTimerFast:immediate:", 1, 1);
}
