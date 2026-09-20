// -[DLWLwipSocket endConnectTimeout] @ 0x100011018
void __cdecl -[DLWLwipSocket endConnectTimeout](DLWLwipSocket *self, SEL a2)
{
  OS_dispatch_source *connectTimer; // x0
  OS_dispatch_source *v4; // x0

  connectTimer = self->connectTimer;
  if ( connectTimer )
  {
    dispatch_source_cancel((dispatch_source_t)connectTimer);
    v4 = self->connectTimer;
    self->connectTimer = 0;
    objc_release(v4);
  }
  ++self->stateIndex;
}
