// -[GCDAsyncUdpSocket suspendSend4Source] @ 0x100225ec4
void __cdecl -[GCDAsyncUdpSocket suspendSend4Source](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *send4Source; // x0

  send4Source = self->send4Source;
  if ( send4Source )
  {
    if ( (self->flags & 0x100) == 0 )
    {
      dispatch_suspend((dispatch_object_t)send4Source);
      self->flags |= 0x100u;
    }
  }
}
