// -[DLWGostSession sendTrojanUserHash] @ 0x10014f0e4 size=0x1bc
void __cdecl -[DLWGostSession sendTrojanUserHash](DLWGostSession *self, SEL a2)
{
  DLWServer *v3; // x20
  __int64 v4; // x21
  unsigned int v5; // w20
  wa_shadowsocks_crypto_s *encryptor; // x8
  unsigned __int64 v7; // x8
  __int64 v8; // x9
  DLWServer *v9; // x20
  wa_crypto_settings_s *v10; // x21
  DLWServer *v11; // x22
  wa_shadowsocks_crypto_s *v12; // x0
  NSData *v13; // x20
  DLWChainSocket *v14; // x19
  __int128 v15; // [xsp+0h] [xbp-60h] BYREF
  __int128 v16; // [xsp+10h] [xbp-50h]
  __int64 v17; // [xsp+20h] [xbp-40h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v4 = *((_QWORD *)-[DLWServer settings](v3, "settings") + 3);
  objc_release(v3);
  v5 = -[DLWGostSession usingWS](self, "usingWS");
  encryptor = self->encryptor;
  if ( encryptor )
    v7 = v4 + self->encryptor->var2->var3 + 2 * sub_1000EACE0(encryptor->var2->var9) + 19;
  else
    LOWORD(v7) = v4 + 17;
  v17 = 0;
  v15 = 0u;
  v16 = 0u;
  v8 = 6;
  if ( !v5 )
    v8 = 0;
  sub_1000C14E4(&v15, v8 + (unsigned __int16)v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server", v15));
  v10 = -[DLWServer settings](v9, "settings");
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  sub_1000C15A0(&v15, v10->var4, *((_QWORD *)-[DLWServer settings](v11, "settings") + 3));
  objc_release(v11);
  objc_release(v9);
  sub_1000C15A0(&v15, "\r\n\x7F", 3);
  sub_1000C15A0(&v15, &unk_10055FA94, 14);
  v12 = self->encryptor;
  if ( v12 )
    sub_10017B63C((int)v12, (int)&v15);
  if ( -[DLWGostSession usingWS](self, "usingWS") )
    -[DLWGostSession websocketFrameWithBytes:](self, "websocketFrameWithBytes:", &v15);
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v17,
            (_QWORD)v16,
            1));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
  -[DLWChainSocket writeData:withTimeout:tag:](v14, "writeData:withTimeout:tag:", v13, -1, -1.0);
  objc_release(v14);
  objc_release(v13);
}