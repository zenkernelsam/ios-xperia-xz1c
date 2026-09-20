// -[DLWLogger _flushFile] @ 0x1001570a0
void __cdecl -[DLWLogger _flushFile](DLWLogger *self, SEL a2)
{
  OS_dispatch_source *flushTimer; // x0
  FILE *currentFileHandle; // x0
  int *v5; // x0
  char *v6; // x0

  self->_flushScheduled = 0;
  flushTimer = self->_flushTimer;
  if ( flushTimer )
    dispatch_source_set_timer((dispatch_source_t)flushTimer, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
  currentFileHandle = self->_currentFileHandle;
  if ( currentFileHandle )
  {
    if ( fflush(currentFileHandle) )
    {
      v5 = __error();
      v6 = strerror(*v5);
      NSLog(&CFSTR("DLWLogger: Error flushing log file: %s").isa, v6);
    }
  }
}
