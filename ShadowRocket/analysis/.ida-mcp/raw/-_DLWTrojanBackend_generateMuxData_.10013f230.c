// -[DLWTrojanBackend generateMuxData] @ 0x10013f230 size=0xc0
id __cdecl -[DLWTrojanBackend generateMuxData](DLWTrojanBackend *self, SEL a2)
{
  DLWBackendAddress *v3; // x20
  wa_address_s *v4; // x21
  const char *v5; // x1
  __int128 v7; // [xsp+0h] [xbp-50h] BYREF
  __int128 v8; // [xsp+10h] [xbp-40h]
  __int64 v9; // [xsp+20h] [xbp-30h]

  v9 = 0;
  v8 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint", 0, 0));
  v4 = -[DLWBackendAddress address](v3, "address");
  objc_release(v3);
  sub_1000C14E4(&v7, v4->var6 + 1LL);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    v5 = "\x03";
  else
    v5 = "\x01";
  sub_1000C15A0(&v7, v5, 1);
  sub_1000C1C14(&v7, v4);
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v9,
               (_QWORD)v8,
               1)));
}