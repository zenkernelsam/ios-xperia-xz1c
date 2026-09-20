// -[GCDAsyncSocket resumeReadSource] @ 0x10021b68c
void __cdecl -[GCDAsyncSocket resumeReadSource](GCDAsyncSocket *self, SEL a2)
{
  if ( (self->flags & 0x100) != 0 )
  {
    dispatch_resume((dispatch_object_t)self->readSource);
    self->flags &= ~0x100u;
  }
}
