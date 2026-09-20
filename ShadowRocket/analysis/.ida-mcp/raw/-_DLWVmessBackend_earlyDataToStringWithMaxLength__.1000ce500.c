// -[DLWVmessBackend earlyDataToStringWithMaxLength:] @ 0x1000ce500 size=0x308
id __cdecl -[DLWVmessBackend earlyDataToStringWithMaxLength:](DLWVmessBackend *self, SEL a2, unsigned __int64 a3)
{
  unsigned __int16 v5; // w20
  id v6; // x22
  void *v7; // x23
  id v8; // x22
  char *v9; // x0
  DLWBackendAddress *v10; // x22
  wa_address_s *v11; // x21
  DLWServer *v12; // x22
  wa_crypto_settings_s *v13; // x21
  void *v14; // x22
  wa_address_s *v15; // x23
  DLWServer *v16; // x23
  DLWBackendAddress *v17; // x24
  DLWBackendAddress *v18; // x19
  __int64 v19; // x19
  __int64 v20; // x20
  id v21; // x0
  __int128 v23; // [xsp+0h] [xbp-80h] BYREF
  __int128 v24; // [xsp+10h] [xbp-70h]
  __int64 v25; // [xsp+20h] [xbp-60h]
  _QWORD v26[3]; // [xsp+30h] [xbp-50h] BYREF

  v25 = 0;
  v24 = 0u;
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags", 0, 0) | 2);
  v5 = (unsigned __int16)-[DLWBackend flags](self, "flags");
  if ( (-[DLWBackend flags](self, "flags") & 0x82000) != 0 )
  {
    sub_1000C14E4(&v23, 512);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    v7 = objc_msgSend(v6, "pendingProxyDataLengthForWrite");
    objc_release(v6);
    if ( (unsigned __int64)v7 < a3 )
      a3 = (unsigned __int64)v7;
    sub_1000C14E4(&v23, a3 + 512);
    if ( a3 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
      v9 = (char *)objc_msgSend(v8, "takeProxyDataWithBytes:length:", v25, a3);
      *(_QWORD *)&v24 = &v9[v24];
      objc_release(v8);
    }
  }
  if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v13 = -[DLWServer settings](v12, "settings");
    objc_release(v12);
    if ( (-[DLWBackend flags](self, "flags") & 0x2000) != 0 )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v14 = (void *)-[DLWServer xtls](v16, "xtls");
      objc_release(v16);
      if ( (v5 & 0x800) != 0 )
        goto LABEL_13;
    }
    else
    {
      v14 = 0;
      if ( (v5 & 0x800) != 0 )
      {
LABEL_13:
        v15 = 0;
        goto LABEL_18;
      }
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v15 = -[DLWBackendAddress address](v17, "address");
    objc_release(v17);
LABEL_18:
    sub_1001D3B20(&v23, v13->var4, v15, -[DLWBackend isDatagram](self, "isDatagram"), v14);
    if ( (v5 & 0x800) != 0 )
      goto LABEL_24;
    goto LABEL_22;
  }
  if ( (-[DLWBackend flags](self, "flags") & 0x80000) != 0 )
  {
    v11 = 0;
    memset(v26, 0, sizeof(v26));
    if ( (v5 & 0x800) == 0 )
    {
      v11 = (wa_address_s *)v26;
      sub_1000C1BA8(v26, "sp.packet-addr.v2fly.arpa", 0);
    }
  }
  else if ( (v5 & 0x800) != 0 )
  {
    v11 = 0;
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v11 = -[DLWBackendAddress address](v10, "address");
    objc_release(v10);
  }
  sub_1001D2A88(self->encryptor, &v23, v11);
  if ( (v5 & 0x800) == 0 )
  {
LABEL_22:
    if ( !-[DLWBackend isDatagram](self, "isDatagram") )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      -[DLWBackendAddress cleanup](v18, "cleanup");
      objc_release(v18);
    }
  }
LABEL_24:
  v19 = v24;
  v20 = ((2 * (((unsigned __int64)(v24 + 2) * (unsigned __int128)0xAAAAAAAAAAAAAAABLL) >> 64)) & 0xFFFFFFFFFFFFFFFCLL)
      - v24
      + 1;
  sub_1000C1908(&v23, 0, v20);
  *(_QWORD *)&v24 = (int)base64_encode_common(v25 + v20, v19, v25, 1, 0);
  v21 = objc_alloc((Class)&OBJC_CLASS___NSString);
  return objc_autoreleaseReturnValue(objc_msgSend(v21, "initWithBytesNoCopy:length:encoding:freeWhenDone:", v25, (_QWORD)v24, 4, 1));
}