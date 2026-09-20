// -[DLWSSHSession suspendWriteSource] @ 0x1000e59cc size=0x74
void __cdecl -[DLWSSHSession suspendWriteSource](DLWSSHSession *self, SEL a2)
{
  unsigned int flags; // w9
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 2) == 0 )
  {
    self->flags = flags | 2;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession writeSource](self, "writeSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession writeSource](self, "writeSource"));
      dispatch_suspend((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}