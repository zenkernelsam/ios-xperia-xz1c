// -[DLWQuicSocket resumeReadSource] @ 0x1000436c0
void __cdecl -[DLWQuicSocket resumeReadSource](DLWQuicSocket *self, SEL a2)
{
  if ( (self->flags & 0x100) != 0 )
  {
    dispatch_resume((dispatch_object_t)self->readSource);
    self->flags &= ~0x100u;
  }
}
