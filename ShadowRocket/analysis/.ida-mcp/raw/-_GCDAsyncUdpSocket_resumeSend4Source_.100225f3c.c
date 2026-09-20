// -[GCDAsyncUdpSocket resumeSend4Source] @ 0x100225f3c
void __cdecl -[GCDAsyncUdpSocket resumeSend4Source](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *send4Source; // x0

  send4Source = self->send4Source;
  if ( send4Source )
  {
    if ( (self->flags & 0x100) != 0 )
    {
      dispatch_resume((dispatch_object_t)send4Source);
      self->flags &= ~0x100u;
    }
  }
}
