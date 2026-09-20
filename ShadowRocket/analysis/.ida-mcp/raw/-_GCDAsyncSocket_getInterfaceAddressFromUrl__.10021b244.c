// -[GCDAsyncSocket getInterfaceAddressFromUrl:] @ 0x10021b244
id __cdecl -[GCDAsyncSocket getInterfaceAddressFromUrl:](GCDAsyncSocket *self, SEL a2, id a3)
{
  void *v3; // x19
  NSData *v4; // x20
  _BYTE v6[2]; // [xsp+Eh] [xbp-82h] BYREF
  char v7[104]; // [xsp+10h] [xbp-80h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "path"));
  if ( objc_msgSend(v3, "length") )
  {
    v6[1] = 1;
    __strlcpy_chk(v7, objc_msgSend(objc_retainAutorelease(v3), "fileSystemRepresentation"), 104, 104);
    v6[0] = strlen(v7) + 2;
    v4 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v6, 106));
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
