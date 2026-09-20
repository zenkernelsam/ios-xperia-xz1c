// -[DLWSnellBackend backendWriteData:] @ 0x1000e9ee4 size=0x3ec
id __cdecl -[DLWSnellBackend backendWriteData:](DLWSnellBackend *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *v5; // x22
  const char *v6; // x21
  size_t v7; // x0
  size_t v8; // x22
  DLWServer *v9; // x21
  wa_crypto_settings_s *v10; // x22
  NSData *v11; // x0
  char *v12; // x21
  DLWBackendAddress *v13; // x22
  unsigned int version; // w8
  NSData *v15; // x20
  wa_obfs_s *tls; // x21
  DLWServer *v17; // x20
  id v18; // x22
  __int16 v20; // [xsp+Ch] [xbp-54h] BYREF
  char v21; // [xsp+Fh] [xbp-51h] BYREF
  __int128 v22; // [xsp+10h] [xbp-50h] BYREF
  __int128 v23; // [xsp+20h] [xbp-40h]
  __int64 v24; // [xsp+30h] [xbp-30h]

  v4 = objc_retain(a3);
  if ( !-[DLWSnellBackend usesQUICProxy](self, "usesQUICProxy") )
  {
    if ( !-[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto") )
    {
      v24 = 0;
      v22 = 0u;
      v23 = 0u;
      v12 = (char *)objc_msgSend(v4, "length");
      v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      sub_1000C14E4(&v22, &v12[*((unsigned __int16 *)-[DLWBackendAddress address](v13, "address") + 11) + 64]);
      objc_release(v13);
      if ( -[DLWBackend isDatagram](self, "isDatagram") && !-[DLWSnellBackend isMux](self, "isMux") )
      {
        sub_1000C15A0(&v22, "\x01", 1);
        -[DLWSnellBackend appendUDPAddressToBuffer:](self, "appendUDPAddressToBuffer:", &v22);
        sub_1000C15A0(&v22, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
      }
      else
      {
        sub_1000C174C(&v22, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
      }
      version = self->version;
      if ( version == 6 )
      {
        if ( !(unsigned int)sub_1001590C0(self->encryptor.legacy, &v22, -[DLWBackend isDatagram](self, "isDatagram")) )
          goto LABEL_18;
      }
      else if ( version < 4 )
      {
        sub_100110228(self->encryptor.legacy, &v22);
      }
      else if ( !(unsigned int)sub_100157D10(self->encryptor.legacy, &v22, -[DLWBackend isDatagram](self, "isDatagram")) )
      {
        goto LABEL_18;
      }
      if ( (-[DLWBackend flags](self, "flags") & 4) == 0 || (-[DLWBackend flags](self, "flags") & 2) != 0 )
      {
        if ( (-[DLWBackend flags](self, "flags") & 8) != 0 )
        {
          tls = self->tls;
          if ( tls->var0 )
          {
            sub_10014E168((int)self->tls, (int)&v22, 0);
          }
          else
          {
            v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v18 = objc_retainAutoreleasedReturnValue(-[DLWServer randomHost](v17, "randomHost"));
            sub_10014E168((int)tls, (int)&v22, (char *)objc_msgSend(objc_retainAutorelease(v18), "UTF8String"));
            objc_release(v18);
            objc_release(v17);
          }
        }
      }
      else
      {
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
        -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", &v22);
      }
      goto LABEL_28;
    }
LABEL_8:
    v11 = (NSData *)objc_retain(v4);
LABEL_29:
    v15 = v11;
    goto LABEL_30;
  }
  if ( (-[DLWBackend flags](self, "flags") & 0x80) != 0 )
    goto LABEL_8;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  v6 = -[NSString UTF8String](objc_retainAutorelease(v5), "UTF8String");
  objc_release(v5);
  if ( !v6 )
    goto LABEL_19;
  v7 = strlen(v6);
  if ( v7 - 256 < 0xFFFFFFFFFFFFFF01LL )
    goto LABEL_19;
  v8 = v7;
  v24 = 0;
  v22 = 0u;
  v23 = 0u;
  sub_1000C14E4(&v22, (char *)objc_msgSend(v4, "length") + v7 + 7);
  sub_1000C15A0(&v22, &unk_10055F528, 3);
  v21 = v8;
  sub_1000C15A0(&v22, &v21, 1);
  sub_1000C15A0(&v22, v6, v8);
  v20 = __rev16(-[DLWBackend port](self, "port"));
  sub_1000C15A0(&v22, &v20, 2);
  sub_1000C15A0(&v22, objc_msgSend(objc_retainAutorelease(v4), "bytes"), objc_msgSend(v4, "length"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v10 = -[DLWServer settings](v9, "settings");
  objc_release(v9);
  if ( (unsigned int)sub_100157FEC(v10, &v22) )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x80);
LABEL_28:
    v11 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v24,
              (_QWORD)v23,
              1));
    goto LABEL_29;
  }
LABEL_18:
  sub_1000C153C(&v22);
LABEL_19:
  v15 = 0;
LABEL_30:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v15);
}