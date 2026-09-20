// -[GCDAsyncUdpSocket suspendReceive6Source] @ 0x100225ff0
void __cdecl -[GCDAsyncUdpSocket suspendReceive6Source](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *receive6Source; // x0

  receive6Source = self->receive6Source;
  if ( receive6Source )
  {
    if ( (self->flags & 0x800) == 0 )
    {
      dispatch_suspend((dispatch_object_t)receive6Source);
      self->flags |= 0x800u;
    }
  }
}
