// -[DLWDoqSocket resumeReadSource] @ 0x1001cbd94 size=0x74
void __cdecl -[DLWDoqSocket resumeReadSource](DLWDoqSocket *self, SEL a2)
{
  unsigned int flags; // w9
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x19

  flags = self->flags;
  if ( (flags & 2) != 0 )
  {
    self->flags = flags & 0xFFFFFFFD;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket readSource](self, "readSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket readSource](self, "readSource"));
      dispatch_resume((dispatch_object_t)v5);
      objc_release(v5);
    }
  }
}