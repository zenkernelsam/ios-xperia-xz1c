// -[DLWLogFileReader closeFile] @ 0x10017195c
void __cdecl -[DLWLogFileReader closeFile](DLWLogFileReader *self, SEL a2)
{
  NSFileHandle *fileHandle; // x0
  NSFileHandle *v4; // x0

  fileHandle = self->_fileHandle;
  if ( fileHandle )
  {
    -[NSFileHandle closeFile](fileHandle, "closeFile");
    v4 = self->_fileHandle;
    self->_fileHandle = 0;
    objc_release(v4);
  }
}
