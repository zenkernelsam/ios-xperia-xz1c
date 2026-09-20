// -[GCDAsyncSocket suspendReadSource] @ 0x10021b654
void __cdecl -[GCDAsyncSocket suspendReadSource](GCDAsyncSocket *self, SEL a2)
{
  if ( (self->flags & 0x100) == 0 )
  {
    dispatch_suspend((dispatch_object_t)self->readSource);
    self->flags |= 0x100u;
  }
}
