// -[DLWKcpSession suspendWriteSource] @ 0x10016c8e0 size=0x74
void __cdecl -[DLWKcpSession suspendWriteSource](DLWKcpSession *self, SEL a2)
{
  unsigned int flags; // w9
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 4) == 0 )
  {
    self->flags = flags | 4;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writeSource](self, "writeSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writeSource](self, "writeSource"));
      dispatch_suspend((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}