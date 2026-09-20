// -[DLWServerNotify sendServerId:] @ 0x1000fff98
void __cdecl -[DLWServerNotify sendServerId:](DLWServerNotify *self, SEL a2, id a3)
{
  id v4; // x19
  NSURL *v5; // x21
  void *v6; // x21
  NSFileHandle *v7; // x21
  NSFileHandle *v8; // x21
  void *v9; // x22
  NSFileHandle *v10; // x20

  v4 = objc_retain(a3);
  if ( !-[DLWServerNotify fileDescriptor](self, "fileDescriptor") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileURL](self, "fileURL"));
    -[DLWServerNotify setFileDescriptor:](
      self,
      "setFileDescriptor:",
      open(-[NSURL fileSystemRepresentation](objc_retainAutorelease(v5), "fileSystemRepresentation"), 1));
    objc_release(v5);
    v6 = objc_msgSend(
           objc_alloc((Class)&OBJC_CLASS___NSFileHandle),
           "initWithFileDescriptor:closeOnDealloc:",
           -[DLWServerNotify fileDescriptor](self, "fileDescriptor"),
           1);
    -[DLWServerNotify setFileHandle:](self, "setFileHandle:", v6);
    objc_release(v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
  -[NSFileHandle truncateFileAtOffset:](v7, "truncateFileAtOffset:", 0);
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "dataUsingEncoding:", 4));
  -[NSFileHandle writeData:](v8, "writeData:", v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServerNotify fileHandle](self, "fileHandle"));
  -[NSFileHandle synchronizeFile](v10, "synchronizeFile");
  objc_release(v10);
  objc_release(v4);
}
