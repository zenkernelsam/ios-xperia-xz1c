// -[DLWQuicSocket suspendReadSource] @ 0x100043688
void __cdecl -[DLWQuicSocket suspendReadSource](DLWQuicSocket *self, SEL a2)
{
  if ( (self->flags & 0x100) == 0 )
  {
    dispatch_suspend((dispatch_object_t)self->readSource);
    self->flags |= 0x100u;
  }
}
