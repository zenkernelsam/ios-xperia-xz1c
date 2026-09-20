// -[DLWTUICSession notifyDidReceiveDatagram:native:] @ 0x100098938 size=0x11c
void __cdecl -[DLWTUICSession notifyDidReceiveDatagram:native:](DLWTUICSession *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  NSMutableDictionary *v6; // x22
  NSNumber *v7; // x23
  void *v8; // x21
  unsigned __int16 v9; // [xsp+Ah] [xbp-36h] BYREF
  unsigned int v10; // [xsp+Ch] [xbp-34h] BYREF

  v5 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v5, "length") >= 0xC )
  {
    v10 = 0;
    if ( -[DLWTUICSession version](self, "version") == 5 )
    {
      v9 = 0;
      objc_msgSend(v5, "getBytes:range:", &v9, 2, 2);
      v10 = v9;
    }
    else
    {
      objc_msgSend(v5, "getBytes:range:", &v10, 2, 4);
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession smap](self, "smap"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v10));
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v7));
    objc_release(v7);
    objc_release(v6);
    if ( v8 )
      -[DLWMuxWindowSession notifyDidReceiveDatagram:streamId:](
        self,
        "notifyDidReceiveDatagram:streamId:",
        v5,
        objc_msgSend(v8, "unsignedIntValue"));
    objc_release(v8);
  }
  objc_release(v5);
}