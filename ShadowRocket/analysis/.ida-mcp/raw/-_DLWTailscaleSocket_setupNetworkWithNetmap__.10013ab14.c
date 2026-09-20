// -[DLWTailscaleSocket setupNetworkWithNetmap:] @ 0x10013ab14
void __cdecl -[DLWTailscaleSocket setupNetworkWithNetmap:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3)
{
  NSMutableArray *v5; // x20
  __int64 v6; // x25
  $A6C11CCAD351BBCF989C7EC59166A331 *var8; // x22
  id v8; // x23
  NSMutableArray *v9; // x22
  __int64 v10; // x26
  $1B71716E0A19126B6C195106B6C87948 *p_var6; // x23
  id v12; // x24
  DLWServer *v13; // x21
  NSString *v14; // x23
  int v15; // w24
  __int64 v16; // x4
  bool v17; // w8

  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", a3->var0.var9));
  if ( a3->var0.var9 >= 1 )
  {
    v6 = 0;
    var8 = a3->var0.var8;
    do
    {
      v8 = objc_retainAutoreleasedReturnValue(
             -[DLWTailscaleSocket stringWithPrefixIP:prefixLen:](
               self,
               "stringWithPrefixIP:prefixLen:",
               var8,
               var8->var1));
      if ( objc_msgSend(v8, "length") )
        -[NSMutableArray addObject:](v5, "addObject:", v8);
      ++var8;
      objc_release(v8);
      ++v6;
    }
    while ( v6 < a3->var0.var9 );
  }
  v9 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", a3->var6.var1));
  if ( a3->var6.var1 >= 1 )
  {
    v10 = 0;
    p_var6 = &a3->var6;
    do
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket stringWithIPAddress:](self, "stringWithIPAddress:", p_var6));
      if ( objc_msgSend(v12, "length") )
        -[NSMutableArray addObject:](v9, "addObject:", v12);
      objc_release(v12);
      ++v10;
      p_var6 = ($1B71716E0A19126B6C195106B6C87948 *)((char *)p_var6 + 16);
    }
    while ( v10 < a3->var6.var1 );
  }
  if ( -[NSMutableArray count](v5, "count") )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServer mtu](v13, "mtu"));
    v15 = -[NSString intValue](v14, "intValue");
    objc_release(v14);
    objc_release(v13);
    if ( v15 >= 1 )
      v16 = (unsigned int)v15;
    else
      v16 = 1280;
    -[DLWLowSocket setupNetworkWithAddresses:nameservers:mtu:](
      self,
      "setupNetworkWithAddresses:nameservers:mtu:",
      v5,
      v9,
      v16);
    -[DLWTailscaleSocket refreshWGConfig](self, "refreshWGConfig");
    v17 = 1;
  }
  else
  {
    v17 = 0;
  }
  self->_networkConfigured = v17;
  -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
  objc_release(v9);
  objc_release(v5);
}
