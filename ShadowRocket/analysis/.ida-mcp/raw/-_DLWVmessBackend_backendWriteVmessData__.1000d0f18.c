// -[DLWVmessBackend backendWriteVmessData:] @ 0x1000d0f18 size=0x2cc
id __cdecl -[DLWVmessBackend backendWriteVmessData:](DLWVmessBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  unsigned __int8 v5; // w0
  $BA7A08443E6A9D080E6E3C303634271E *encryptor; // x8
  NSData *v7; // x20
  NSData *v8; // x0
  int v9; // w8
  bool v10; // zf
  __int64 v11; // x23
  __int64 v12; // x25
  unsigned __int64 v13; // x24
  __int64 v14; // x21
  DLWWSBackend *v15; // x20
  NSData *v16; // x20
  _OWORD v18[2]; // [xsp+0h] [xbp-A0h] BYREF
  __int64 v19; // [xsp+20h] [xbp-80h]
  __int128 v20; // [xsp+30h] [xbp-70h] BYREF
  __int128 v21; // [xsp+40h] [xbp-60h]
  __int64 v22; // [xsp+50h] [xbp-50h]

  v4 = (NSData *)objc_retain(a3);
  v22 = 0;
  v20 = 0u;
  v21 = 0u;
  v5 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  encryptor = self->encryptor;
  if ( (v5 & 0x20) != 0 )
  {
    if ( !encryptor )
      goto LABEL_23;
  }
  else
  {
    if ( !encryptor )
      goto LABEL_23;
    if ( *((_BYTE *)encryptor->var1 + 112) == 2 && *((unsigned __int8 *)encryptor + 232) <= 0xFu )
    {
      if ( (-[DLWBackend flags](self, "flags") & 0x80000) != 0 )
      {
        -[DLWVmessBackend backendEncodePacketWithBuffer:data:](self, "backendEncodePacketWithBuffer:data:", &v20, v4);
        v7 = objc_retainAutoreleasedReturnValue(
               +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                 &OBJC_CLASS___NSData,
                 "dataWithBytesNoCopy:length:freeWhenDone:",
                 v22,
                 (_QWORD)v21,
                 1));
        objc_release(v4);
        v4 = v7;
      }
      v8 = objc_retain(v4);
      v4 = v8;
      goto LABEL_29;
    }
  }
  if ( *((unsigned __int8 *)encryptor + 232) <= 0xFu )
  {
    v9 = *((unsigned __int8 *)encryptor->var1 + 112);
    v10 = v9 == 37 || v9 == 20;
    if ( v10 && (char *)-[NSData length](v4, "length") - 16367 <= (char *)0xFFFFFFFFFFFFBFFELL )
    {
      sub_1000C14E4(&v20, (char *)-[NSData length](v4, "length") + 18 * (-[NSData length](v4, "length") >> 12) + 18);
      v19 = 0;
      memset(v18, 0, sizeof(v18));
      sub_1000C14E4(v18, 4114);
      if ( -[NSData length](v4, "length") )
      {
        v11 = 0;
        v12 = 0;
        do
        {
          v13 = v12 + 4096;
          if ( v12 + 4096 <= -[NSData length](v4, "length") )
            v14 = 4096;
          else
            v14 = -[NSData length](v4, "length") + v11;
          sub_1000C174C(v18, (char *)-[NSData bytes](objc_retainAutorelease(v4), "bytes") + v12, v14);
          sub_1001D20E8(self->encryptor, v18);
          sub_1000C16F4(&v20, v18);
          v11 -= 4096;
          v12 += 4096;
        }
        while ( v13 < -[NSData length](v4, "length") );
      }
      sub_1000C153C(v18);
      goto LABEL_26;
    }
  }
LABEL_23:
  if ( (-[DLWBackend flags](self, "flags") & 0x80000) != 0 )
  {
    -[DLWVmessBackend backendEncodePacketWithBuffer:data:](self, "backendEncodePacketWithBuffer:data:", &v20, v4);
  }
  else
  {
    sub_1000C14E4(&v20, (char *)-[NSData length](v4, "length") + 32);
    sub_1000C174C(&v20, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
    sub_1001D20E8(self->encryptor, &v20);
  }
LABEL_26:
  if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
    -[DLWWSBackend websocketBinaryFrame:](v15, "websocketBinaryFrame:", &v20);
    objc_release(v15);
  }
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
           &OBJC_CLASS___NSData,
           "dataWithBytesNoCopy:length:freeWhenDone:",
           v22,
           (_QWORD)v21,
           1));
LABEL_29:
  v16 = v8;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v16);
}