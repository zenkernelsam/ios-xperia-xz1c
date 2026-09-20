// -[GCDAsyncUdpSocket suspendReceive4Source] @ 0x100225fb4
void __cdecl -[GCDAsyncUdpSocket suspendReceive4Source](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *receive4Source; // x0

  receive4Source = self->receive4Source;
  if ( receive4Source )
  {
    if ( (self->flags & 0x400) == 0 )
    {
      dispatch_suspend((dispatch_object_t)receive4Source);
      self->flags |= 0x400u;
    }
  }
}
