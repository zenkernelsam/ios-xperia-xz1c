// -[DLWMapLocalAction contentType] @ 0x1001d71f8
id __cdecl -[DLWMapLocalAction contentType](DLWMapLocalAction *self, SEL a2)
{
  int dataType; // w8
  __CFString *mimeType; // x0

  dataType = self->_dataType;
  switch ( dataType )
  {
    case 4:
      return objc_autoreleaseReturnValue(CFSTR("video/mp4"));
    case 3:
      return objc_autoreleaseReturnValue(CFSTR("text/plain"));
    case 1:
      return objc_autoreleaseReturnValue(CFSTR("image/gif"));
  }
  if ( self->_mimeType )
    mimeType = (__CFString *)self->_mimeType;
  else
    mimeType = CFSTR("application/octet-stream");
  return objc_autoreleaseReturnValue(objc_retain(mimeType));
}
