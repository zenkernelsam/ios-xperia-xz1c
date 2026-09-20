// -[DLWPolicyGroup isUse] @ 0x10005a238
bool __cdecl -[DLWPolicyGroup isUse](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v2; // x20
  void *v3; // x19
  unsigned __int8 v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("use")));
  objc_release(v2);
  if ( v3 )
    v4 = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("true"));
  else
    v4 = 0;
  objc_release(v3);
  return v4;
}
