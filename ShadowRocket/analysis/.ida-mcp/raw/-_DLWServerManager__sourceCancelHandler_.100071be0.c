// -[DLWServerManager _sourceCancelHandler] @ 0x100071be0
void __cdecl -[DLWServerManager _sourceCancelHandler](DLWServerManager *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  if ( -[DLWServerManager fileDescriptor](self, "fileDescriptor") >= 1 )
  {
    close(-[DLWServerManager fileDescriptor](self, "fileDescriptor"));
    -[DLWServerManager setFileDescriptor:](self, "setFileDescriptor:", 0);
  }
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager source](self, "source"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServerManager source](self, "source"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWServerManager setSource:](self, "setSource:", 0);
  }
}
