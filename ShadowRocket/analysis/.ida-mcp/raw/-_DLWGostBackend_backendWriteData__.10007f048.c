// -[DLWGostBackend backendWriteData:] @ 0x10007f048 size=0xe0
id __cdecl -[DLWGostBackend backendWriteData:](DLWGostBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  NSData *v5; // x20
  __int16 v7; // [xsp+Eh] [xbp-42h] BYREF
  __int128 v8; // [xsp+10h] [xbp-40h] BYREF
  __int128 v9; // [xsp+20h] [xbp-30h]
  __int64 v10; // [xsp+30h] [xbp-20h]

  v4 = (NSData *)objc_retain(a3);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v10 = 0;
    v8 = 0u;
    v9 = 0u;
    sub_1000C14E4(&v8, (char *)-[NSData length](v4, "length") + 2);
    v7 = bswap32((unsigned int)-[NSData length](v4, "length")) >> 16;
    sub_1000C15A0(&v8, &v7, 2);
    sub_1000C15A0(&v8, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v10,
             (_QWORD)v9,
             1));
    objc_release(v4);
    v4 = v5;
  }
  return objc_autoreleaseReturnValue(v4);
}