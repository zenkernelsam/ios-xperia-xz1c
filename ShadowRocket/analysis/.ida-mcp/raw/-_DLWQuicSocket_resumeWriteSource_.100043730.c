// -[DLWQuicSocket resumeWriteSource] @ 0x100043730
void __cdecl -[DLWQuicSocket resumeWriteSource](DLWQuicSocket *self, SEL a2)
{
  if ( (self->flags & 0x200) != 0 )
  {
    dispatch_resume((dispatch_object_t)self->writeSource);
    self->flags &= ~0x200u;
  }
}
