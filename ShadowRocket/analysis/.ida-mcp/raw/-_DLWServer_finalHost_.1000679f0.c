// -[DLWServer finalHost] @ 0x1000679f0
id __cdecl -[DLWServer finalHost](DLWServer *self, SEL a2)
{
  NSDictionary *v3; // x21
  id v4; // x19
  NSString *v5; // x0
  NSString *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("address")));
  objc_release(v3);
  if ( v4 && objc_msgSend(v4, "length") )
    v5 = (NSString *)objc_retain(v4);
  else
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
