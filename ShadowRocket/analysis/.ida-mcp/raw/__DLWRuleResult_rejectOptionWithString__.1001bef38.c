// +[DLWRuleResult rejectOptionWithString:] @ 0x1001bef38
unsigned __int8 __cdecl +[DLWRuleResult rejectOptionWithString:](id a1, SEL a2, id a3)
{
  void *v3; // x19
  unsigned __int8 v4; // w20

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "substringFromIndex:", 7));
  if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("TINYGIF")) & 1) != 0 )
  {
    v4 = 4;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("IMG")) & 1) != 0 )
  {
    v4 = 3;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("200")) & 1) != 0 )
  {
    v4 = 5;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("DICT")) & 1) != 0 )
  {
    v4 = 1;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("ARRAY")) & 1) != 0 )
  {
    v4 = 2;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("DROP")) & 1) != 0 )
  {
    v4 = 6;
  }
  else if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("NO-DROP")) & 1) != 0 )
  {
    v4 = 7;
  }
  else if ( (unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("VIDEO")) )
  {
    v4 = 8;
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
