// -[DLWLwipSocket endReadTimeout] @ 0x100011234
void __cdecl -[DLWLwipSocket endReadTimeout](DLWLwipSocket *self, SEL a2)
{
  OS_dispatch_source *readTimer; // x0
  OS_dispatch_source *v4; // x0

  readTimer = self->readTimer;
  if ( readTimer )
  {
    dispatch_source_cancel((dispatch_source_t)readTimer);
    v4 = self->readTimer;
    self->readTimer = 0;
    objc_release(v4);
  }
}
