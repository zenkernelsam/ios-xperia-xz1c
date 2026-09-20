// +[GCDAsyncSocket getHost:port:family:fromAddress:] @ 0x100221a9c size=0x178
bool __cdecl +[GCDAsyncSocket getHost:port:family:fromAddress:](
        id a1,
        SEL a2,
        id *a3,
        unsigned __int16 *a4,
        char *a5,
        id a6)
{
  id v10; // x19
  __int128 *v11; // x24
  int v12; // w8
  char v13; // w8
  __int128 v14; // q0
  bool v15; // w20
  _BYTE v17[28]; // [xsp+0h] [xbp-60h] BYREF

  v10 = objc_retain(a6);
  if ( (unsigned __int64)objc_msgSend(v10, "length") < 0x10 )
    goto LABEL_20;
  v11 = (__int128 *)objc_msgSend(objc_retainAutorelease(v10), "bytes");
  v12 = *((unsigned __int8 *)v11 + 1);
  if ( v12 == 30 )
  {
    if ( (unsigned __int64)objc_msgSend(v10, "length") >= 0x1C )
    {
      v14 = *v11;
      *(_OWORD *)&v17[12] = *(__int128 *)((char *)v11 + 12);
      *(_OWORD *)v17 = v14;
      if ( a3 )
        *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "hostFromSockaddr6:", v17)));
      if ( a4 )
        *a4 = (unsigned __int16)objc_msgSend(a1, "portFromSockaddr6:", v17);
      if ( !a5 )
        goto LABEL_19;
      v13 = 30;
      goto LABEL_18;
    }
LABEL_20:
    v15 = 0;
    goto LABEL_21;
  }
  if ( v12 != 2 || (unsigned __int64)objc_msgSend(v10, "length") < 0x10 )
    goto LABEL_20;
  *(_OWORD *)v17 = *v11;
  if ( a3 )
    *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "hostFromSockaddr4:", v17)));
  if ( a4 )
    *a4 = (unsigned __int16)objc_msgSend(a1, "portFromSockaddr4:", v17);
  if ( !a5 )
    goto LABEL_19;
  v13 = 2;
LABEL_18:
  *a5 = v13;
LABEL_19:
  v15 = 1;
LABEL_21:
  objc_release(v10);
  return v15;
}