// +[GCDAsyncSocket hostFromAddress:] @ 0x10022192c size=0x6c
id __cdecl +[GCDAsyncSocket hostFromAddress:](id a1, SEL a2, id a3)
{
  unsigned int v3; // w21
  id v4; // x0
  void *v5; // x19
  id v6; // x20
  id v8; // [xsp+8h] [xbp-28h] BYREF

  v8 = 0;
  v3 = (unsigned int)objc_msgSend(a1, "getHost:port:fromAddress:", &v8, 0, a3);
  v4 = objc_retain(v8);
  v5 = v4;
  v6 = 0;
  if ( v3 )
    v6 = objc_retain(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}