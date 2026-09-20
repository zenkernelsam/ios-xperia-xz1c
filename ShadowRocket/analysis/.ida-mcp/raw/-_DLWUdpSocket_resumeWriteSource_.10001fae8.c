// -[DLWUdpSocket resumeWriteSource] @ 0x10001fae8
void __cdecl -[DLWUdpSocket resumeWriteSource](DLWUdpSocket *self, SEL a2)
{
  unsigned int flags; // w8
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 2) != 0 )
  {
    self->flags = flags & 0xFFFFFFFD;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket writeSource](self, "writeSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket writeSource](self, "writeSource"));
      dispatch_resume((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}
