// -[DLWDispatchUDPSocket suspendReadSource] @ 0x1000218ac size=0x6c
void __cdecl -[DLWDispatchUDPSocket suspendReadSource](DLWDispatchUDPSocket *self, SEL a2)
{
  unsigned int flags; // w8
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 1) == 0 )
  {
    self->flags = flags | 1;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket readSource](self, "readSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket readSource](self, "readSource"));
      dispatch_suspend((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}