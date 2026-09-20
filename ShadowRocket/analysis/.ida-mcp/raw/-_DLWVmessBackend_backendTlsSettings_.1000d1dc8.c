// -[DLWVmessBackend backendTlsSettings] @ 0x1000d1dc8 size=0x264
id __cdecl -[DLWVmessBackend backendTlsSettings](DLWVmessBackend *self, SEL a2)
{
  id v3; // x20
  DLWServer *v5; // x20
  id v6; // x19
  DLWServer *v7; // x20
  id v8; // x22
  void *v9; // x23
  NSNumber *v10; // x21
  DLWBackendAddress *v11; // x22
  wa_address_s *v12; // x23
  __int64 v13; // x22
  DLWServer *v14; // x21
  NSNumber *v15; // x23
  NSNumber *v16; // x21
  const __CFString *v17; // x3
  void *v18; // x0

  if ( (-[DLWBackend flags](self, "flags") & 0x1000) != 0 && !self->ossl )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v5, "backendTlsSettings"));
    objc_release(v5);
    if ( self->vless_stream )
    {
LABEL_6:
      v3 = objc_retain(v6);
LABEL_14:
      objc_release(v6);
      return objc_autoreleaseReturnValue(v3);
    }
    if ( (-[DLWBackend flags](self, "flags") & 0x2000) != 0 )
    {
      v3 = objc_msgSend(v6, "mutableCopy");
      v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      v12 = -[DLWBackendAddress address](v11, "address");
      objc_release(v11);
      v13 = sub_1001D3AF0(v12);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v15 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", -[DLWServer xtls](v14, "xtls")));
      objc_msgSend(v3, "setObject:forKey:", v15, CFSTR("GCDAsyncSocketXTLSVersion"));
      objc_release(v15);
      objc_release(v14);
      v16 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 2));
      objc_msgSend(v3, "setObject:forKey:", v16, CFSTR("GCDAsyncSocketXTLSReadOffset"));
      objc_release(v16);
      v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLong:", v13));
      v17 = CFSTR("GCDAsyncSocketXTLSWriteOffset");
      v18 = v3;
    }
    else
    {
      if ( (-[DLWBackend flags](self, "flags") & 0x200000) == 0 )
        goto LABEL_6;
      v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParams](v7, "obfsParams"));
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "options"));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectForKeyedSubscript:", CFSTR("header")));
      objc_release(v9);
      objc_release(v8);
      objc_release(v7);
      if ( !-[NSNumber length](v10, "length")
        || (unsigned int)-[NSNumber isEqualToString:](v10, "isEqualToString:", CFSTR("none")) )
      {
        objc_release(v10);
        goto LABEL_6;
      }
      v18 = objc_msgSend(v6, "mutableCopy");
      v3 = v18;
      v17 = CFSTR("DLWQuicScoketObfsHeader");
    }
    objc_msgSend(v18, "setObject:forKey:", v10, v17);
    objc_release(v10);
    goto LABEL_14;
  }
  v3 = 0;
  return objc_autoreleaseReturnValue(v3);
}