// -[DLWSSBackend handshakeBuffer:] @ 0x1001bc858 size=0x444
void __cdecl -[DLWSSBackend handshakeBuffer:](DLWSSBackend *self, SEL a2, wa_buf_s *a3)
{
  DLWServer *v5; // x22
  wa_crypto_settings_s *v6; // x21
  const char *v7; // x1
  DLWBackendAddress *v8; // x22
  wa_address_s *v9; // x0
  __int64 v10; // x8
  id v11; // x22
  char *v12; // x23
  char *v13; // x22
  uint32_t v14; // w24
  unsigned __int64 v15; // x25
  unsigned __int8 v16; // w22
  unsigned __int8 v17; // w0
  unsigned __int8 v18; // w0
  __int64 v19; // x8
  unsigned __int64 v20; // x8
  id v21; // x22
  DLWServer *v22; // x26
  __int64 v23; // x0
  DLWServer *v24; // x26
  DLWBackendAddress *v25; // x25
  DLWServer *v26; // x25
  wa_shadowsocks_crypto_s *encryptor; // x8
  int v28; // w26
  unsigned __int64 var2; // x21
  id v30; // x21
  wa_shadowsocks_crypto_s *v31; // x0
  unsigned __int8 v32; // w21
  unsigned __int8 v33; // w0
  DLWWSBackend *v34; // x20
  __int16 v35; // [xsp+Eh] [xbp-72h] BYREF
  $A5A50BFE5FA4AAD6FA38939656133387 var0; // [xsp+10h] [xbp-70h] BYREF
  __int64 v37; // [xsp+20h] [xbp-60h]

  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v6 = -[DLWServer settings](v5, "settings");
  objc_release(v5);
  var0 = 0u;
  v37 = 0;
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    if ( -[DLWUoTBackend isUoTVersion2](self, "isUoTVersion2") )
      v7 = "sp.v2.udp-over-tcp.arpa";
    else
      v7 = "sp.udp-over-tcp.arpa";
    sub_1000C1BA8(&var0, v7, 0);
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v9 = -[DLWBackendAddress address](v8, "address");
    v10 = *(_QWORD *)&v9->var1;
    var0 = v9->var0;
    v37 = v10;
    objc_release(v8);
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
  v12 = (char *)objc_msgSend(v11, "pendingProxyDataLengthForWrite");
  objc_release(v11);
  v13 = &v12[HIWORD(v37)];
  if ( *(&v6->var9 + 3) )
  {
    v14 = arc4random_uniform(0x384u);
    v13 += (unsigned int)(unsigned __int16)v14 + 2;
  }
  else
  {
    v14 = 0;
  }
  v15 = sub_10017B5C0(self->encryptor, v13);
  v16 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v17 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v16 & 4) != 0 )
  {
    if ( (v17 & 2) != 0 )
    {
      v21 = 0;
      goto LABEL_22;
    }
    v22 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](v22, "randomHost"));
    objc_release(v22);
    v23 = -[DLWBackend httpRequstWrapLengthWithHost:](self, "httpRequstWrapLengthWithHost:", v21);
LABEL_20:
    v15 += v23;
    goto LABEL_22;
  }
  if ( (v17 & 8) != 0 )
  {
    v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](v24, "randomHost"));
    objc_release(v24);
    v23 = sub_10014E124((int)self->tls, (char *)objc_msgSend(objc_retainAutorelease(v21), "UTF8String"));
    goto LABEL_20;
  }
  v18 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v19 = 8;
  if ( v15 < 0x7E )
    v19 = 6;
  v20 = v19 + v15;
  if ( (v18 & 0x20) != 0 )
    v15 = v20;
  v21 = 0;
LABEL_22:
  sub_1000C14E4(a3, v15);
  sub_1000C1C14(a3, &var0);
  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    v25 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    -[DLWBackendAddress cleanup](v25, "cleanup");
    objc_release(v25);
  }
  if ( *(&v6->var9 + 3) )
  {
    v35 = bswap32(v14) >> 16;
    sub_1000C15A0(a3, &v35, 2);
  }
  v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  if ( -[DLWServer ota](v26, "ota") && (encryptor = self->encryptor) != 0 )
  {
    v28 = dword_10055F6C0[encryptor->var2->var9];
    objc_release(v26);
    if ( !v28 )
      sub_10017BA68(self->encryptor, a3);
  }
  else
  {
    objc_release(v26);
  }
  if ( *(&v6->var9 + 3) )
  {
    var2 = a3->var2;
    sub_1000C15A0(a3, 0, (unsigned __int16)v14);
    arc4random_buf(&a3->var4[var2], (unsigned __int16)v14);
  }
  if ( v12 )
  {
    v30 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    a3->var2 += (unsigned __int64)objc_msgSend(v30, "takeProxyDataWithBytes:length:", &a3->var4[a3->var2], v12);
    objc_release(v30);
  }
  v31 = self->encryptor;
  if ( v31 )
    sub_10017B63C((int)v31, (int)a3);
  v32 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v33 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v32 & 4) != 0 )
  {
    if ( (v33 & 2) == 0 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
      -[DLWBackend httpRequstWrap:host:](self, "httpRequstWrap:host:", a3, v21);
    }
  }
  else if ( (v33 & 8) != 0 )
  {
    sub_10014E168((int)self->tls, (int)a3, (char *)objc_msgSend(objc_retainAutorelease(v21), "UTF8String"));
  }
  else if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
  {
    v34 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
    -[DLWWSBackend websocketBinaryFrame:](v34, "websocketBinaryFrame:", a3);
    objc_release(v34);
  }
  objc_release(v21);
}