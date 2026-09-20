// -[DLWServer properties] @ 0x100060e74
id __cdecl -[DLWServer properties](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned int v4; // w21
  void *v6; // x0
  _QWORD v7[23]; // [xsp+0h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v4 = -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("WireGuard"));
  objc_release(v3);
  if ( v4 )
  {
    v7[0] = CFSTR("uuid");
    v7[1] = CFSTR("type");
    v7[2] = CFSTR("host");
    v7[3] = CFSTR("port");
    v7[4] = CFSTR("title");
    v7[5] = CFSTR("udp");
    v7[6] = CFSTR("data");
    v7[7] = CFSTR("created");
    v7[8] = CFSTR("updated");
    v7[9] = CFSTR("publicKey");
    v7[10] = CFSTR("privateKey");
    v7[11] = CFSTR("password");
    v7[12] = CFSTR("dns");
    v7[13] = CFSTR("ip");
    v7[14] = CFSTR("mtu");
    v7[15] = CFSTR("keepalive");
    v7[16] = CFSTR("reserved");
    v7[17] = CFSTR("ping");
    v7[18] = CFSTR("flag");
    v7[19] = CFSTR("weight");
    v7[20] = CFSTR("obfs");
    v7[21] = CFSTR("obfsParam");
    v7[22] = CFSTR("chain");
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v7, 23)));
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "properties"));
    return objc_autoreleaseReturnValue(v6);
  }
}
