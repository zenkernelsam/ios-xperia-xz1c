// sub_10017D510 @ 0x10017d510
__int64 __fastcall sub_10017D510(void *a1, __int64 a2, __int64 a3, __int64 a4)
{
  id v7; // x19
  NSData *v8; // x20

  v7 = objc_retain(a1);
  if ( a3 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithPbuf:](&OBJC_CLASS___NSData, "dataWithPbuf:", a3));
    pbuf_free(a3);
    objc_msgSend(v7, "tcpClientDidReceiveData:", v8);
    objc_release(v8);
    a4 = 0;
  }
  else
  {
    if ( !(_DWORD)a4 )
      a4 = tcp_close(a2);
    objc_msgSend(v7, "tcpClientDidClose");
  }
  objc_release(v7);
  return a4;
}
