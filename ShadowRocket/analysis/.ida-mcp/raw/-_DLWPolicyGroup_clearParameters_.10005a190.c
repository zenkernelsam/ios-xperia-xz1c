// -[DLWPolicyGroup clearParameters] @ 0x10005a190
void __cdecl -[DLWPolicyGroup clearParameters](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x19
  NSMutableDictionary *v5; // x21
  NSMutableDictionary *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("use")));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  if ( v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v6, "setObject:forKeyedSubscript:", v4, CFSTR("use"));
    objc_release(v6);
  }
  objc_release(v4);
}
