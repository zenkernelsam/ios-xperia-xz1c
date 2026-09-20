// -[DLWServerNotify dealloc] @ 0x100100628
void __cdecl -[DLWServerNotify dealloc](DLWServerNotify *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20
  NSFileHandle *v5; // x20
  NSFileHandle *v6; // x20
  NSFileHandle *v7; // x20
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify source](self, "source"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify source](self, "source"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWServerNotify setSource:](self, "setSource:", 0);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
    objc_release(v5);
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
      -[NSFileHandle truncateFileAtOffset:](v6, "truncateFileAtOffset:", 0);
      objc_release(v6);
      v7 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
      -[NSFileHandle closeFile](v7, "closeFile");
      objc_release(v7);
      -[DLWServerNotify setFileHandle:](self, "setFileHandle:", 0);
    }
  }
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWServerNotify;
  -[DLWServerNotify dealloc](&v8, "dealloc");
}
