// -[DLWUdpSocket suspendWriteSource] @ 0x10001fa7c
void __cdecl -[DLWUdpSocket suspendWriteSource](DLWUdpSocket *self, SEL a2)
{
  unsigned int flags; // w8
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 2) == 0 )
  {
    self->flags = flags | 2;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket writeSource](self, "writeSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket writeSource](self, "writeSource"));
      dispatch_suspend((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}
