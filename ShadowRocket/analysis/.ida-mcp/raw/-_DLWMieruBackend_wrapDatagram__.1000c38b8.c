// -[DLWMieruBackend wrapDatagram:] @ 0x1000c38b8 size=0x16c
id __cdecl -[DLWMieruBackend wrapDatagram:](DLWMieruBackend *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackendAddress *v5; // x21
  NSData *v6; // x20
  void *v7; // x0
  __int64 isa_high; // x21
  unsigned int v9; // w0
  __int128 v11; // [xsp+0h] [xbp-50h] BYREF
  __int128 v12; // [xsp+10h] [xbp-40h]
  __int64 v13; // [xsp+20h] [xbp-30h]
  __int16 v14; // [xsp+2Eh] [xbp-22h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v6 = -[DLWBackendAddress address](v5, "address");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_msgSend(v4, "length");
    isa_high = HIWORD(v6[2].super.isa);
    if ( (unsigned __int64)v7 <= 65532 - isa_high )
    {
      v9 = (unsigned int)objc_msgSend(v4, "length");
      v14 = bswap32(isa_high + v9 + 3) >> 16;
      v13 = 0;
      v11 = 0u;
      v12 = 0u;
      sub_1000C14E4(&v11, (unsigned __int16)(isa_high + v9 + 3) + 4LL);
      sub_1000C15A0(&v11, &unk_10055F4C2, 1);
      sub_1000C15A0(&v11, &v14, 2);
      sub_1000C15A0(&v11, &unk_10055F4C4, 3);
      sub_1000C1C14(&v11, v6);
      sub_1000C15A0(&v11, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
      sub_1000C15A0(&v11, "\xFF", 1);
      v6 = objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v13,
               (_QWORD)v12,
               1));
    }
    else
    {
      v6 = 0;
    }
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}