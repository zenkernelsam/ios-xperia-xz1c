// -[DLWDispatchUDPSocket resumeWriteSource] @ 0x1000219f0 size=0x6c
void __cdecl -[DLWDispatchUDPSocket resumeWriteSource](DLWDispatchUDPSocket *self, SEL a2)
{
  unsigned int flags; // w8
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 2) != 0 )
  {
    self->flags = flags & 0xFFFFFFFD;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket writeSource](self, "writeSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket writeSource](self, "writeSource"));
      dispatch_resume((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}