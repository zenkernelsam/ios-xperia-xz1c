// -[DLWDoqSocket resumeWriteSource] @ 0x1001cbe7c size=0x74
void __cdecl -[DLWDoqSocket resumeWriteSource](DLWDoqSocket *self, SEL a2)
{
  unsigned int flags; // w9
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 4) != 0 )
  {
    self->flags = flags & 0xFFFFFFFB;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket writeSource](self, "writeSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket writeSource](self, "writeSource"));
      dispatch_resume((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}