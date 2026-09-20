// -[DLWSSRBackend backendWriteData:] @ 0x100162bb8 size=0xcc
id __cdecl -[DLWSSRBackend backendWriteData:](DLWSSRBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  NSData *v5; // x20
  __int128 v7; // [xsp+0h] [xbp-50h] BYREF
  __int128 v8; // [xsp+10h] [xbp-40h]
  __int64 v9; // [xsp+20h] [xbp-30h]

  v4 = (NSData *)objc_retain(a3);
  if ( -[NSData length](v4, "length") )
  {
    v9 = 0;
    v8 = 0u;
    sub_1000C14E4(&v7, (char *)-[NSData length](v4, "length", 0, 0) + 64);
    sub_1000C174C(&v7, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
    -[DLWSSRBackend encryptBuffer:](self, "encryptBuffer:", &v7);
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v9,
             (_QWORD)v8,
             1));
    objc_release(v4);
    v4 = v5;
  }
  return objc_autoreleaseReturnValue(v4);
}