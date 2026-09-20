// -[DLWDNSTunnel queryWithHost:server:options:callbackQueue:block:] @ 0x1000e29c8 size=0x128
void __cdecl -[DLWDNSTunnel queryWithHost:server:options:callbackQueue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int64 a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x23
  id v15; // x24
  NSArray *v16; // x25
  id v17; // [xsp+0h] [xbp-50h] BYREF

  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retain(a6);
  v15 = objc_retain(a7);
  if ( objc_msgSend(v13, "length") )
  {
    v17 = v13;
    v16 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v17, 1));
  }
  else
  {
    v16 = 0;
  }
  -[DLWDNSTunnel queryWithHost:servers:cacheKey:options:callbackQueue:block:](
    self,
    "queryWithHost:servers:cacheKey:options:callbackQueue:block:",
    v12,
    v16,
    0,
    a5,
    v14,
    v15);
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
}