// -[DLWTailscaleSocket magicDNSAddressForName:type:] @ 0x100138914
id __cdecl -[DLWTailscaleSocket magicDNSAddressForName:type:](
        DLWTailscaleSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4)
{
  int v4; // w21
  id v6; // x19
  id v7; // x0
  void *v8; // x20
  void *v9; // x0
  void *v10; // x21

  v4 = a4;
  v6 = objc_retain(a3);
  if ( v4 == 28 || v4 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket magicDNSRecordForNameOnQueue:](self, "magicDNSRecordForNameOnQueue:", v6));
    v8 = v7;
    if ( v4 == 1 )
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip4"));
    else
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip6"));
    v10 = v9;
    objc_release(v8);
  }
  else
  {
    v10 = 0;
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
