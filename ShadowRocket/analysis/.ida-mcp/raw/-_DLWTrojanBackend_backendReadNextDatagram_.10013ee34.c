// -[DLWTrojanBackend backendReadNextDatagram] @ 0x10013ee34 size=0xa8
id __cdecl -[DLWTrojanBackend backendReadNextDatagram](DLWTrojanBackend *self, SEL a2)
{
  unsigned int v3; // w0
  wa_buf_s *buf; // x8
  __int128 v6; // [xsp+0h] [xbp-50h] BYREF
  __int128 v7; // [xsp+10h] [xbp-40h]
  __int64 v8; // [xsp+20h] [xbp-30h]

  v8 = 0;
  v6 = 0u;
  v7 = 0u;
  v3 = sub_10013E09C(self, self->buf);
  if ( (v3 & 0x80000000) != 0 )
    return objc_autoreleaseReturnValue(0);
  buf = self->buf;
  if ( buf->var2 < v3 )
    return objc_autoreleaseReturnValue(0);
  sub_1000C1680(&v6, buf->var4, v3);
  sub_1000C189C(self->buf, 0);
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v8,
               (_QWORD)v7,
               1)));
}