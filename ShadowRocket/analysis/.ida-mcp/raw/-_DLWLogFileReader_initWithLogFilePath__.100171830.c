// -[DLWLogFileReader initWithLogFilePath:] @ 0x100171830
DLWLogFileReader *__cdecl -[DLWLogFileReader initWithLogFilePath:](DLWLogFileReader *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogFileReader *v5; // x20
  NSFileHandle *v6; // x0
  NSFileHandle *fileHandle; // x8
  NSMutableData *v8; // x0
  NSMutableData *readBuffer; // x8
  DLWLogFileReader *v10; // x21
  objc_super v12; // [xsp+10h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWLogFileReader;
  v5 = -[DLWLogFileReader init](&v12, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSFileHandle fileHandleForReadingAtPath:](&OBJC_CLASS___NSFileHandle, "fileHandleForReadingAtPath:", v4));
    fileHandle = v5->_fileHandle;
    v5->_fileHandle = v6;
    objc_release(fileHandle);
    if ( !v5->_fileHandle )
    {
      NSLog(&CFSTR("DLWLogFileReader: Failed to open file handle for reading at path: %@").isa, v4);
      v10 = 0;
      goto LABEL_6;
    }
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    readBuffer = v5->_readBuffer;
    v5->_readBuffer = v8;
    objc_release(readBuffer);
  }
  v10 = objc_retain(v5);
LABEL_6:
  objc_release(v4);
  objc_release(v5);
  return v10;
}
