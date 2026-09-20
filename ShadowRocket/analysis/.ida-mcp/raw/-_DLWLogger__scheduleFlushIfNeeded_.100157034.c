// -[DLWLogger _scheduleFlushIfNeeded] @ 0x100157034
void __cdecl -[DLWLogger _scheduleFlushIfNeeded](DLWLogger *self, SEL a2)
{
  OS_dispatch_source *flushTimer; // x19
  dispatch_time_t v3; // x1

  if ( !self->_flushScheduled )
  {
    flushTimer = self->_flushTimer;
    if ( flushTimer )
    {
      self->_flushScheduled = 1;
      v3 = dispatch_time(0, (__int64)(self->_flushInterval * 1000000000.0));
      dispatch_source_set_timer((dispatch_source_t)flushTimer, v3, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
    }
  }
}
