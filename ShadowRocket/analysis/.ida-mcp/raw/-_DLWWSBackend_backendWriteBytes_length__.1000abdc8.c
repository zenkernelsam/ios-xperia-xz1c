// -[DLWWSBackend backendWriteBytes:length:] @ 0x1000abdc8 size=0x98
id __cdecl -[DLWWSBackend backendWriteBytes:length:](DLWWSBackend *self, SEL a2, const char *a3, unsigned __int64 a4)
{
  __int64 v7; // x8
  __int128 v9; // [xsp+0h] [xbp-50h] BYREF
  __int128 v10; // [xsp+10h] [xbp-40h]
  __int64 v11; // [xsp+20h] [xbp-30h]

  v11 = 0;
  v9 = 0u;
  v10 = 0u;
  v7 = 8;
  if ( a4 < 0x7E )
    v7 = 6;
  sub_1000C14E4(&v9, v7 + a4);
  sub_1000C174C(&v9, a3, a4);
  -[DLWWSBackend websocketBinaryFrame:](self, "websocketBinaryFrame:", &v9);
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v11,
               (_QWORD)v10,
               1,
               v9)));
}