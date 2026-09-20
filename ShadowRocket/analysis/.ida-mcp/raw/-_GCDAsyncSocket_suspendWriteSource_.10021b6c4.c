// -[GCDAsyncSocket suspendWriteSource] @ 0x10021b6c4
void __cdecl -[GCDAsyncSocket suspendWriteSource](GCDAsyncSocket *self, SEL a2)
{
  if ( (self->flags & 0x200) == 0 )
  {
    dispatch_suspend((dispatch_object_t)self->writeSource);
    self->flags |= 0x200u;
  }
}
