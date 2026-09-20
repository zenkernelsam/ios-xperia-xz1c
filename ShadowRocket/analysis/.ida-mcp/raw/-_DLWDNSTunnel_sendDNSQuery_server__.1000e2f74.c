// -[DLWDNSTunnel sendDNSQuery:server:] @ 0x1000e2f74 size=0xd0
void __cdecl -[DLWDNSTunnel sendDNSQuery:server:](DLWDNSTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  NSArray *v8; // x22
  id v9; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( objc_msgSend(v7, "length") )
  {
    v9 = v7;
    v8 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v9, 1));
  }
  else
  {
    v8 = 0;
  }
  -[DLWDNSTunnel sendDNSQuery:servers:](self, "sendDNSQuery:servers:", v6, v8);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}