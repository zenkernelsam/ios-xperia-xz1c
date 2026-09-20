// -[DLWUdpSocket resumeReadSource] @ 0x10001fa10
void __cdecl -[DLWUdpSocket resumeReadSource](DLWUdpSocket *self, SEL a2)
{
  unsigned int flags; // w8
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 1) != 0 )
  {
    self->flags = flags & 0xFFFFFFFE;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket readSource](self, "readSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket readSource](self, "readSource"));
      dispatch_resume((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}
