// -[GCDAsyncUdpSocket resumeSend6Source] @ 0x100225f78
void __cdecl -[GCDAsyncUdpSocket resumeSend6Source](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *send6Source; // x0

  send6Source = self->send6Source;
  if ( send6Source )
  {
    if ( (self->flags & 0x200) != 0 )
    {
      dispatch_resume((dispatch_object_t)send6Source);
      self->flags &= ~0x200u;
    }
  }
}
