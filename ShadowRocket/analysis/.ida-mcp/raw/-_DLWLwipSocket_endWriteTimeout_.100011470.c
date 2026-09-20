// -[DLWLwipSocket endWriteTimeout] @ 0x100011470
void __cdecl -[DLWLwipSocket endWriteTimeout](DLWLwipSocket *self, SEL a2)
{
  OS_dispatch_source *writeTimer; // x0
  OS_dispatch_source *v4; // x0

  writeTimer = self->writeTimer;
  if ( writeTimer )
  {
    dispatch_source_cancel((dispatch_source_t)writeTimer);
    v4 = self->writeTimer;
    self->writeTimer = 0;
    objc_release(v4);
  }
}
