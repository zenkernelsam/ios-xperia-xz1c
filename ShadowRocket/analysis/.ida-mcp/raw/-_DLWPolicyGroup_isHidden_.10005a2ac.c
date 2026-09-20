// -[DLWPolicyGroup isHidden] @ 0x10005a2ac
bool __cdecl -[DLWPolicyGroup isHidden](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v2; // x20
  void *v3; // x19
  unsigned __int8 v4; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("hidden")));
  objc_release(v2);
  if ( v3 )
  {
    if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("1")) & 1) != 0 )
      v4 = 1;
    else
      v4 = (unsigned __int8)objc_msgSend(v3, "isEqualToString:", CFSTR("true"));
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
