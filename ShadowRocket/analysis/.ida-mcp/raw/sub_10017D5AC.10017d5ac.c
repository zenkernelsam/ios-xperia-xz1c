// sub_10017D5AC @ 0x10017d5ac
__int64 __fastcall sub_10017D5AC(void *a1, __int64 a2, unsigned int a3)
{
  id v5; // x0
  void *v6; // x19
  char v7; // w20
  DLWLogger *v8; // x21

  v5 = objc_retain(a1);
  v6 = v5;
  if ( v5 )
  {
    objc_msgSend(v5, "tcpClientDidSentDataWithLength:", a3);
    v7 = 0;
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("client_sent_func error"));
      objc_release(v8);
    }
    tcp_abort(a2);
    v7 = -13;
  }
  objc_release(v6);
  return (unsigned int)v7;
}
