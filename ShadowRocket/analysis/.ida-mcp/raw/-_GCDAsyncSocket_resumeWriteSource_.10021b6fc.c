// -[GCDAsyncSocket resumeWriteSource] @ 0x10021b6fc
void __cdecl -[GCDAsyncSocket resumeWriteSource](GCDAsyncSocket *self, SEL a2)
{
  if ( (self->flags & 0x200) != 0 )
  {
    dispatch_resume((dispatch_object_t)self->writeSource);
    self->flags &= ~0x200u;
  }
}
