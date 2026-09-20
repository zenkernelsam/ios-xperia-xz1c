// -[DLWMieruSession bufferReceivedMeta:payload:stream:] @ 0x10009fb4c size=0x198
void __cdecl -[DLWMieruSession bufferReceivedMeta:payload:stream:](
        DLWMieruSession *self,
        SEL a2,
        $993F955CB88D8405B38E71BDEEC0F076 *a3,
        id a4,
        id a5)
{
  id v7; // x19
  id v8; // x20
  void *v9; // x21
  void *v10; // x21
  NSNumber *v11; // x21
  void *v12; // x23
  void *v13; // x24
  __int64 v14; // x1
  void *v15; // x23
  NSData *v16; // x22
  void *v17; // x22
  __int128 v18; // [xsp+0h] [xbp-50h] BYREF
  __int64 v19; // [xsp+10h] [xbp-40h]

  v7 = objc_retain(a4);
  v8 = objc_retain(a5);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "recvBuffer"));
  objc_release(v9);
  if ( !v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    objc_msgSend(v8, "setRecvBuffer:", v10);
    objc_release(v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", a3->var4));
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "recvBuffer"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectForKeyedSubscript:", v11));
  objc_release(v13);
  objc_release(v12);
  if ( !v13 )
  {
    v15 = (void *)objc_opt_new(&OBJC_CLASS___DLWMieruReceivedPacket, v14);
    v18 = *(_OWORD *)&a3->var0;
    v19 = *(_QWORD *)&a3->var6;
    objc_msgSend(v15, "setMeta:", &v18);
    if ( v7 )
    {
      objc_msgSend(v15, "setPayload:", v7);
    }
    else
    {
      v16 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
      objc_msgSend(v15, "setPayload:", v16);
      objc_release(v16);
    }
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "recvBuffer"));
    objc_msgSend(v17, "setObject:forKeyedSubscript:", v15, v11);
    objc_release(v17);
    objc_release(v15);
  }
  objc_release(v11);
  objc_release(v8);
  objc_release(v7);
}