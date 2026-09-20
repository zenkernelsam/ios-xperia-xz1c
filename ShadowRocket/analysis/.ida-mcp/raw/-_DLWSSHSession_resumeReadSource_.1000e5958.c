// -[DLWSSHSession resumeReadSource] @ 0x1000e5958 size=0x74
void __cdecl -[DLWSSHSession resumeReadSource](DLWSSHSession *self, SEL a2)
{
  unsigned int flags; // w9
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 1) != 0 )
  {
    self->flags = flags & 0xFFFFFFFE;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession readSource](self, "readSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession readSource](self, "readSource"));
      dispatch_resume((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}