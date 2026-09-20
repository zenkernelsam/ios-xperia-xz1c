// -[DLWVmessBackend backendXUDPPacketWithBuffer:data:] @ 0x1000d0d50 size=0x1c8
void __cdecl -[DLWVmessBackend backendXUDPPacketWithBuffer:data:](DLWVmessBackend *self, SEL a2, wa_buf_s *a3, id a4)
{
  id v6; // x19
  DLWBackendAddress *v7; // x23
  wa_address_s *v8; // x22
  unsigned int v9; // w23
  unsigned __int64 v10; // x9
  unsigned __int64 v11; // x9
  __int64 v12; // x9
  __int64 v13; // x8
  char v14; // w25
  unsigned int v15; // w26
  unsigned __int64 globalId; // x8
  unsigned __int64 v17; // [xsp+0h] [xbp-50h] BYREF
  __int16 v18; // [xsp+9h] [xbp-47h] BYREF
  char v19; // [xsp+Bh] [xbp-45h]
  __int16 v20; // [xsp+Ch] [xbp-44h]
  __int16 v21; // [xsp+Eh] [xbp-42h] BYREF

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v8 = -[DLWBackendAddress address](v7, "address");
  objc_release(v7);
  v9 = -[DLWBackend flags](self, "flags");
  if ( (v9 & 0x400000) != 0 )
  {
    v13 = v8->var6 + 2LL;
    v14 = 2;
  }
  else
  {
    do
    {
      v10 = __ldaxr((unsigned __int64 *)&qword_1008015F8);
      v11 = v10 + 1;
    }
    while ( __stlxr(v11, (unsigned __int64 *)&qword_1008015F8) );
    self->globalId = v11;
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x400000);
    v12 = 10;
    if ( !self->globalId )
      v12 = 2;
    v13 = v12 + v8->var6;
    v14 = 1;
  }
  v15 = v13 + 3;
  sub_1000C14E4(a3, (char *)objc_msgSend(v6, "length") + v13 + 35);
  v21 = bswap32(v15) >> 16;
  sub_1000C15A0(a3, &v21, 2);
  v18 = 0;
  v19 = v14;
  v20 = 513;
  sub_1000C15A0(a3, &v18, 5);
  sub_1001D28B4(a3, v8);
  if ( (v9 & 0x400000) == 0 )
  {
    globalId = self->globalId;
    if ( globalId )
    {
      v17 = bswap64(globalId);
      sub_1000C15A0(a3, &v17, 8);
    }
  }
  LOWORD(v17) = bswap32((unsigned int)objc_msgSend(v6, "length")) >> 16;
  sub_1000C15A0(a3, &v17, 2);
  sub_1000C15A0(a3, objc_msgSend(objc_retainAutorelease(v6), "bytes"), objc_msgSend(v6, "length"));
  objc_release(v6);
}