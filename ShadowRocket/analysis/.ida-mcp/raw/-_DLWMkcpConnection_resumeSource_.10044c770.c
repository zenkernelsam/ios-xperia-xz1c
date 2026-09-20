// -[DLWMkcpConnection resumeSource] @ 0x10044c770
void __cdecl -[DLWMkcpConnection resumeSource](DLWMkcpConnection *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x19

  if ( -[DLWMkcpConnection suspended](self, "suspended") )
  {
    -[DLWMkcpConnection setSuspended:](self, "setSuspended:", 0);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection source](self, "source"));
    objc_release(v3);
    if ( v3 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection source](self, "source"));
      dispatch_resume((dispatch_object_t)v4);
      objc_release(v4);
    }
  }
}
