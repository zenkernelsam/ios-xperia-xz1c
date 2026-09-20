// +[GCDAsyncUdpSocket getHost:port:family:fromAddress:] @ 0x10022cdac size=0x148
bool __cdecl +[GCDAsyncUdpSocket getHost:port:family:fromAddress:](
        id a1,
        SEL a2,
        id *a3,
        unsigned __int16 *a4,
        int *a5,
        id a6)
{
  id v10; // x19
  unsigned __int8 *v11; // x24
  int v12; // w8
  bool v13; // w21
  int v14; // w8

  v10 = objc_retain(a6);
  if ( (unsigned __int64)objc_msgSend(v10, "length") < 0x10 )
    goto LABEL_18;
  v11 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v10), "bytes");
  v12 = v11[1];
  if ( v12 != 30 )
  {
    if ( v12 == 2 && (unsigned __int64)objc_msgSend(v10, "length") >= 0x10 )
    {
      if ( a3 )
        *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "hostFromSockaddr4:", v11)));
      if ( a4 )
        *a4 = (unsigned __int16)objc_msgSend(a1, "portFromSockaddr4:", v11);
      v13 = 1;
      if ( a5 )
      {
        v14 = 2;
LABEL_23:
        *a5 = v14;
        goto LABEL_24;
      }
      goto LABEL_24;
    }
LABEL_18:
    if ( a3 )
      *a3 = 0;
    if ( a4 )
      *a4 = 0;
    v14 = 0;
    v13 = 0;
    if ( a5 )
      goto LABEL_23;
    goto LABEL_24;
  }
  if ( (unsigned __int64)objc_msgSend(v10, "length") < 0x1C )
    goto LABEL_18;
  if ( a3 )
    *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "hostFromSockaddr6:", v11)));
  if ( a4 )
    *a4 = (unsigned __int16)objc_msgSend(a1, "portFromSockaddr6:", v11);
  v13 = 1;
  if ( a5 )
  {
    v14 = 30;
    goto LABEL_23;
  }
LABEL_24:
  objc_release(v10);
  return v13;
}