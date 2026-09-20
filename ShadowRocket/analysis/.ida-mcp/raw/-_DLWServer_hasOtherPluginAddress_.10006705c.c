// -[DLWServer hasOtherPluginAddress] @ 0x10006705c
bool __cdecl -[DLWServer hasOtherPluginAddress](DLWServer *self, SEL a2)
{
  NSDictionary *v3; // x19
  NSUInteger v4; // x21
  NSDictionary *v5; // x21
  NSString *v6; // x19
  NSDictionary *v7; // x22
  NSString *v8; // x21
  NSString *v9; // x22
  NSString *v10; // x22
  NSString *v11; // x22
  NSString *v12; // x23
  unsigned int v13; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v4 = -[NSDictionary count](v3, "count");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("address")));
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v8 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", CFSTR("port")));
    objc_release(v7);
    if ( !-[NSString length](v8, "length") )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWServer port](self, "port"));
      objc_release(v8);
      v8 = v9;
    }
    if ( !-[NSString length](v6, "length") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      objc_release(v6);
      v6 = v10;
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    if ( -[NSString isEqualToString:](v6, "isEqualToString:", v11) )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWServer port](self, "port"));
      v13 = !-[NSString isEqualToString:](v8, "isEqualToString:", v12);
      objc_release(v12);
    }
    else
    {
      LOBYTE(v13) = 1;
    }
    objc_release(v11);
    objc_release(v8);
    objc_release(v6);
  }
  else
  {
    LOBYTE(v13) = 0;
  }
  return v13;
}
