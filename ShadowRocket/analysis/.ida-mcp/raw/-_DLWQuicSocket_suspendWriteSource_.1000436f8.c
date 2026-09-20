// -[DLWQuicSocket suspendWriteSource] @ 0x1000436f8
void __cdecl -[DLWQuicSocket suspendWriteSource](DLWQuicSocket *self, SEL a2)
{
  if ( (self->flags & 0x200) == 0 )
  {
    dispatch_suspend((dispatch_object_t)self->writeSource);
    self->flags |= 0x200u;
  }
}
