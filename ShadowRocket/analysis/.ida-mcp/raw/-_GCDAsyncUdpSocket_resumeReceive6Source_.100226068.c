// -[GCDAsyncUdpSocket resumeReceive6Source] @ 0x100226068
void __cdecl -[GCDAsyncUdpSocket resumeReceive6Source](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *receive6Source; // x0

  receive6Source = self->receive6Source;
  if ( receive6Source )
  {
    if ( (self->flags & 0x800) != 0 )
    {
      dispatch_resume((dispatch_object_t)receive6Source);
      self->flags &= ~0x800u;
    }
  }
}
