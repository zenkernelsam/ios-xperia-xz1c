// -[DLWDNSTunnel dummyIpRecordForName:type:] @ 0x1000dc6cc size=0xd8
id __cdecl -[DLWDNSTunnel dummyIpRecordForName:type:](DLWDNSTunnel *self, SEL a2, id a3, unsigned __int16 a4)
{
  int v4; // w21
  id v6; // x22
  DLWDNSContext *v7; // x23
  id v8; // x19
  id v9; // x0
  void *v10; // x20

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext dummyIpRecordForName:](v7, "dummyIpRecordForName:", v6));
  objc_release(v6);
  objc_release(v7);
  if ( v4 == 28 )
  {
    if ( -[DLWDNSTunnel supportsIPv6](self, "supportsIPv6") )
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "fakeIPv4ToIPv6"));
    else
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("::ffff:"), "stringByAppendingString:", v8));
  }
  else
  {
    v9 = objc_retain(v8);
  }
  v10 = v9;
  objc_release(v8);
  return objc_autoreleaseReturnValue(v10);
}