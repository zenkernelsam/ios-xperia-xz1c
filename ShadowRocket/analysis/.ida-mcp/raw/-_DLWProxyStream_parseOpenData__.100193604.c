// -[DLWProxyStream parseOpenData:] @ 0x100193604
void __cdecl -[DLWProxyStream parseOpenData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int8 *v5; // x21
  NSMutableData *v6; // x22
  int v7; // w21
  _BYTE *v8; // x0
  bool v9; // zf
  DLWHTTPParser *v10; // x21
  NSData *v11; // x21
  GCDAsyncSocket *v12; // x20
  _DWORD v13[2]; // [xsp+8h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5OpenData](self, "socks5OpenData"));
    if ( -[NSMutableData length](v6, "length") )
    {
      objc_release(v6);
LABEL_6:
      -[DLWProxyStream parseSocks5OpenData:](self, "parseSocks5OpenData:", v4);
      goto LABEL_7;
    }
    v7 = *v5;
    objc_release(v6);
    if ( v7 == 5 )
      goto LABEL_6;
    if ( (unsigned __int64)objc_msgSend(v4, "length") >= 6
      && ((v8 = objc_msgSend(objc_retainAutorelease(v4), "bytes"), *(_WORD *)v8 == 790) ? (v9 = v8[2] == 1) : (v9 = 0),
          v9) )
    {
      *(_DWORD *)((char *)v13 + 3) = 721551872;
      v13[0] = 66325;
      v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v13, 7));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
      -[GCDAsyncSocket writeData:withTimeout:tag:](v12, "writeData:withTimeout:tag:", v11, -18, -1.0);
      objc_release(v12);
      objc_release(v11);
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
      -[DLWHTTPParser setType:](v10, "setType:", 1);
      objc_release(v10);
      -[DLWProxyStream parseHTTPOpenData:](self, "parseHTTPOpenData:", v4);
    }
  }
  else
  {
    -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -1, 2048);
  }
LABEL_7:
  objc_release(v4);
}
