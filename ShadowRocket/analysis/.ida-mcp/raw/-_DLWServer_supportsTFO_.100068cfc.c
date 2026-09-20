// -[DLWServer supportsTFO] @ 0x100068cfc
bool __cdecl -[DLWServer supportsTFO](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned __int8 v4; // w21
  NSDictionary *v6; // x19
  id v7; // x20
  unsigned __int8 v8; // w21

  if ( -[DLWServer tfo](self, "tfo") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
    v4 = -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("none"));
    objc_release(v3);
    if ( (v4 & 1) != 0 )
      return 1;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("tfo")));
  v8 = (unsigned __int8)objc_msgSend(v7, "boolValue");
  objc_release(v7);
  objc_release(v6);
  return v8;
}
